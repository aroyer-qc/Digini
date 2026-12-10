//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb_device.cpp
//
//-------------------------------------------------------------------------------------------------

#include "lib_digini.h"

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED)

USB_DeviceBackendDriver USB_Backend;
#if (USE_USB_CDC_DRIVER == DEF_ENABLED)
USB_CDC_ACM_Driver myUSB_CDC(USB_Backend);
#endif

static USB_DeviceDriver* s_pActiveUSBDevice = nullptr;

USB_DeviceDriver::USB_DeviceDriver(USB_DeviceBackend& Backend)
    : m_Backend(Backend)
{
    memset(&m_USBD, 0, sizeof(m_USBD));
    m_Configured = false;
    m_Suspended = false;
    m_InClassCallback = false;
    m_Initialized = false;
    m_ControlRxCount = 0;
    m_ConfigurationDescriptorLength = 0;
#if DIGINI_USB_DEVICE_CLASSES
    m_InInterrupt = false;
#endif
}

bool USB_DeviceDriver::Initialize(void)
{
    if(m_Initialized)
    {
        return true;
    }

    if(!InitializeClass())
    {
        return false;
    }

    uint16_t ConfigurationLength = 0;
    const uint8_t* pConfiguration = GetClassConfiguration(&ConfigurationLength);
    if((pConfiguration == nullptr) || (ConfigurationLength < 2U) ||
       (ConfigurationLength > sizeof(m_ConfigurationDescriptor)))
    {
        return false;
    }
    memcpy(m_ConfigurationDescriptor, pConfiguration, ConfigurationLength);
    m_ConfigurationDescriptorLength = ConfigurationLength;

    s_pActiveUSBDevice = this;

    static USBD_ClassTypeDef Class =
    {
        ClassInit,
        ClassDeInit,
        ClassSetup,
        ClassControlTxComplete,
        ClassControlRxComplete,
        ClassDataIn,
        ClassDataOut,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        ClassGetFSConfiguration,
        nullptr,
        nullptr,
#if (USBD_SUPPORT_USER_STRING_DESC == 1U)
        ClassGetUserString
#endif
    };

    if((USBD_Init(&m_USBD, GetDescriptors(), 0) != USBD_OK) ||
       (USBD_RegisterClass(&m_USBD, &Class) != USBD_OK))
    {
        return false;
    }

    m_USBD.pUserData[0] = this;
    if(USBD_Start(&m_USBD) != USBD_OK)
    {
        return false;
    }

    m_Initialized = true;
    return true;
}

void USB_DeviceDriver::Process(void)
{
    if(!m_Initialized)
    {
        return;
    }

    uint32_t InterruptState = __get_PRIMASK();
    __disable_irq();
    ProcessClass();
    __set_PRIMASK(InterruptState);

#if DIGINI_USB_DEVICE_CLASSES
    if((m_InInterrupt == false) && (InterruptState == 0) && IsConfigured())
    {
        ProcessTask();
    }
#endif
}

bool USB_DeviceDriver::IsConfigured(void) const
{
    return m_Configured && !m_Suspended;
}

USBD_HandleTypeDef* USB_DeviceDriver::GetUSBDHandle(void)
{
    return &m_USBD;
}

USB_DeviceBackend& USB_DeviceDriver::GetBackend(void)
{
    return m_Backend;
}

void USB_DeviceDriver::EndpointHaltCleared(uint8_t Endpoint)
{
    HandleEndpointHaltCleared(Endpoint);
}

USB_DeviceDriver* USB_DeviceDriver::GetActiveDevice(void)
{
    return s_pActiveUSBDevice;
}

void USB_DeviceDriver::OnUsbBusReset(void)
{
    m_Configured = false;
    m_Suspended = false;
    m_ControlRxCount = 0;
    m_Backend.ResetEndpoints();
    (void)USBD_LL_SetSpeed(&m_USBD, USBD_SPEED_FULL);
    (void)USBD_LL_Reset(&m_USBD);
}

void USB_DeviceDriver::OnUsbSuspend(void)
{
    m_Suspended = true;
    (void)USBD_LL_Suspend(&m_USBD);
}

void USB_DeviceDriver::OnUsbWakeup(void)
{
    m_Suspended = false;
    (void)USBD_LL_Resume(&m_USBD);
}

void USB_DeviceDriver::OnUsbSetupPacket(const uint8_t* pSetup)
{
    CancelClassControl();
    m_ControlRxCount = 0;
    (void)USBD_LL_SetupStage(&m_USBD, const_cast<uint8_t*>(pSetup));
}

void USB_DeviceDriver::OnUsbControlOut(const uint8_t* pData, uint16_t Length)
{
    m_ControlRxCount += Length;
    uint8_t* pBuffer = m_USBD.ep_out[0].pbuffer;
    if((Length != 0U) && (pData != nullptr) && (pBuffer != nullptr))
    {
        memcpy(pBuffer, pData, Length);
    }
    (void)USBD_LL_DataOutStage(&m_USBD, 0, pBuffer);
}

void USB_DeviceDriver::OnUsbEndpointRx(uint8_t Endpoint)
{
    (void)USBD_LL_DataOutStage(&m_USBD, Endpoint, nullptr);
}

void USB_DeviceDriver::OnUsbEndpointTx(uint8_t Endpoint)
{
    (void)USBD_LL_DataInStage(&m_USBD, Endpoint, nullptr);
}

void USB_DeviceDriver::OnUsbInterruptComplete(void)
{
    Process();
}

void USB_DeviceDriver::IRQHandler(void)
{
#if DIGINI_USB_DEVICE_CLASSES
    m_InInterrupt = true;
#endif
    m_Backend.HandleInterrupt(*this);
#if DIGINI_USB_DEVICE_CLASSES
    m_InInterrupt = false;
#endif
}

void USB_DeviceDriver::SetEndpointState(uint8_t Endpoint, USB_DeviceDirection_e Direction,
                                        USB_DeviceEndpointState_e State)
{
    m_Backend.SetEndpointState(Endpoint, Direction, State);
}

void USB_DeviceDriver::ConfigureEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction,
                                         USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize)
{
    m_Backend.ConfigureEndpoint(Endpoint, Direction, Type, MaxPacketSize);
    USBD_EndpointTypeDef* pEndpoint = (Direction == USB_DEVICE_DIRECTION_IN) ?
        &m_USBD.ep_in[Endpoint] : &m_USBD.ep_out[Endpoint];
    pEndpoint->maxpacket = MaxPacketSize;
    pEndpoint->is_used = 1U;
}

bool USB_DeviceDriver::IsEndpointTxReady(uint8_t Endpoint) const
{
    return m_Backend.IsEndpointTxReady(Endpoint);
}

bool USB_DeviceDriver::IsEndpointTxStalled(uint8_t Endpoint) const
{
    return m_Backend.IsEndpointTxStalled(Endpoint);
}

bool USB_DeviceDriver::IsEndpointRxBlocked(uint8_t Endpoint) const
{
    return m_Backend.IsEndpointRxBlocked(Endpoint);
}

void USB_DeviceDriver::EnableEndpointRx(uint8_t Endpoint, uint16_t Capacity)
{
    m_Backend.EnableEndpointRx(Endpoint, Capacity);
}

uint16_t USB_DeviceDriver::GetEndpointRxLength(uint8_t Endpoint) const
{
    return m_Backend.GetEndpointRxLength(Endpoint);
}

void USB_DeviceDriver::ReadEndpointRx(uint8_t Endpoint, uint8_t* pData, uint16_t Length)
{
    m_Backend.ReadEndpointRx(Endpoint, pData, Length);
}

void USB_DeviceDriver::Transmit(uint8_t Endpoint, const uint8_t* pData, uint16_t Length)
{
    if(Endpoint < 16U)
    {
        m_USBD.ep_in[Endpoint].pbuffer = const_cast<uint8_t*>(pData);
        m_USBD.ep_in[Endpoint].total_length = Length;
        m_Backend.Transmit(Endpoint, pData, Length);
    }
}

void USB_DeviceDriver::ControlSend(const uint8_t* pData, uint16_t Length, uint16_t Requested)
{
    uint16_t SendLength = (Length < Requested) ? Length : Requested;
    if(SendLength == 0U)
    {
        if(!m_InClassCallback)
        {
            (void)USBD_CtlSendStatus(&m_USBD);
        }
        return;
    }

    (void)USBD_CtlSendData(&m_USBD, const_cast<uint8_t*>(pData), SendLength);
}

void USB_DeviceDriver::StallControl(void)
{
    CancelClassControl();
    USBD_CtlError(&m_USBD, &m_USBD.request);
}

USB_DeviceDriver* USB_DeviceDriver::GetDeviceFromHandle(USBD_HandleTypeDef* pDevice)
{
    return (pDevice == nullptr) ? nullptr :
        static_cast<USB_DeviceDriver*>(pDevice->pUserData[0]);
}

uint8_t USB_DeviceDriver::ClassInit(USBD_HandleTypeDef* pDevice, uint8_t Configuration)
{
    (void)Configuration;
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    pDriver->ResetClassState();
    pDriver->ConfigureClassEndpoints();
    pDriver->m_Configured = true;
    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassDeInit(USBD_HandleTypeDef* pDevice, uint8_t Configuration)
{
    (void)Configuration;
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    pDriver->m_Configured = false;
    pDriver->CancelClassControl();
    pDriver->ResetClassState();
    pDriver->m_Backend.ResetNonControlEndpoints();
    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassSetup(USBD_HandleTypeDef* pDevice, USBD_SetupReqTypedef* pRequest)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if((pDriver == nullptr) || (pRequest == nullptr))
    {
        return USBD_FAIL;
    }

    pDriver->m_InClassCallback = true;
    bool Handled = pDriver->HandleClassSetup(pRequest->bmRequest, pRequest->bRequest,
        pRequest->wValue, pRequest->wIndex, pRequest->wLength);
    pDriver->m_InClassCallback = false;

    if(!Handled)
    {
        USBD_CtlError(pDevice, pRequest);
        return USBD_FAIL;
    }

    if(pDevice->ep0_state == USBD_EP0_STALL)
    {
        return USBD_FAIL;
    }

    if((pRequest->wLength == 0U) &&
       (((pRequest->bmRequest & USB_REQ_RECIPIENT_MASK) == USB_REQ_RECIPIENT_DEVICE) ||
        (((pRequest->bmRequest & USB_REQ_RECIPIENT_MASK) == USB_REQ_RECIPIENT_ENDPOINT) &&
         ((pRequest->bmRequest & USB_REQ_TYPE_MASK) != USB_REQ_TYPE_STANDARD))))
    {
        (void)USBD_CtlSendStatus(pDevice);
    }

    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassControlTxComplete(USBD_HandleTypeDef* pDevice)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    pDriver->m_InClassCallback = true;
    pDriver->ControlTransmitComplete();
    pDriver->m_InClassCallback = false;
    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassControlRxComplete(USBD_HandleTypeDef* pDevice)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    if(pDriver->ControlReceivePending())
    {
        uint16_t Received = (pDriver->m_ControlRxCount <= UINT16_MAX) ?
            static_cast<uint16_t>(pDriver->m_ControlRxCount) : 0U;
        pDriver->m_InClassCallback = true;
        pDriver->HandleClassControlOut(nullptr, Received);
        pDriver->m_InClassCallback = false;
        return (pDevice->ep0_state == USBD_EP0_STALL) ? USBD_FAIL : USBD_OK;
    }
    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassDataIn(USBD_HandleTypeDef* pDevice, uint8_t Endpoint)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    pDriver->HandleClassEndpointTX(Endpoint);
    return USBD_OK;
}

uint8_t USB_DeviceDriver::ClassDataOut(USBD_HandleTypeDef* pDevice, uint8_t Endpoint)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    pDriver->HandleClassEndpointRX(Endpoint);
    return USBD_OK;
}

uint8_t* USB_DeviceDriver::ClassGetFSConfiguration(uint16_t* pLength)
{
    USB_DeviceDriver* pDriver = s_pActiveUSBDevice;
    if(pDriver == nullptr)
    {
        *pLength = 0;
        return nullptr;
    }
    *pLength = pDriver->m_ConfigurationDescriptorLength;
    return pDriver->m_ConfigurationDescriptor;
}

uint8_t* USB_DeviceDriver::ClassGetUserString(USBD_HandleTypeDef* pDevice, uint8_t Index,
                                               uint16_t* pLength)
{
    USB_DeviceDriver* pDriver = GetDeviceFromHandle(pDevice);
    return (pDriver == nullptr) ? nullptr : pDriver->GetUserStringDescriptor(Index, pLength);
}

#endif
