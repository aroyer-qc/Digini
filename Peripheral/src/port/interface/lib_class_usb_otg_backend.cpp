#include "lib_digini.h"

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && \
    (defined(STM32F7xx) || defined(STM32H7xx))

extern "C" void DebugTrap(int32_t Reason);

STM32_USB_OTG_Backend::STM32_USB_OTG_Backend(void)
    : m_Controller{}, m_pEventSink(nullptr), m_ReceiveArmed{}, m_TransmitBusy{},
      m_MaxPacketSize{}, m_ReceiveLength{}, m_ReceiveBuffer{}, m_TransmitBuffer{}, m_Address(0)
{
}

USB_DeviceCapabilities_t STM32_USB_OTG_Backend::GetCapabilities(void) const
{
    return {DIGINI_USB_OTG_ENDPOINT_COUNT, false};
}

void STM32_USB_OTG_Backend::CheckResult(bool Success) const
{
    if(!Success)
    {
        DebugTrap(DIGINI_USB_OTG_IRQ);
    }
}

uint8_t STM32_USB_OTG_Backend::GetAddress(uint8_t Endpoint, USB_DeviceDirection_e Direction) const
{
    CheckResult((Endpoint < DIGINI_USB_OTG_ENDPOINT_COUNT) &&
                ((Direction == USB_DEVICE_DIRECTION_IN) || (Direction == USB_DEVICE_DIRECTION_OUT)));
    return Endpoint | ((Direction == USB_DEVICE_DIRECTION_IN) ? 0x80U : 0U);
}

volatile uint32_t& STM32_USB_OTG_Backend::EndpointControl(uint8_t Endpoint, USB_DeviceDirection_e Direction) const
{
    (void)GetAddress(Endpoint, Direction);
    uintptr_t Base = reinterpret_cast<uintptr_t>(m_Controller.Instance);
    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        return reinterpret_cast<USB_OTG_INEndpointTypeDef*>(
            Base + USB_OTG_IN_ENDPOINT_BASE + Endpoint * USB_OTG_EP_REG_SIZE)->DIEPCTL;
    }
    return reinterpret_cast<USB_OTG_OUTEndpointTypeDef*>(
        Base + USB_OTG_OUT_ENDPOINT_BASE + Endpoint * USB_OTG_EP_REG_SIZE)->DOEPCTL;
}

void STM32_USB_OTG_Backend::ReadUniqueId(uint32_t* pWords) const
{
    const volatile uint32_t* pId = reinterpret_cast<const volatile uint32_t*>(UID_BASE);
    for(uint8_t Index = 0; Index < 3U; ++Index)
    {
        pWords[Index] = pId[Index];
    }
}

bool STM32_USB_OTG_Backend::Initialize(void)
{
    NVIC_DisableIRQ(DIGINI_USB_OTG_IRQ);
    m_Controller.Instance = DIGINI_USB_OTG;
    m_Controller.Init.dev_endpoints = DIGINI_USB_OTG_ENDPOINT_COUNT;
    m_Controller.Init.speed = PCD_SPEED_FULL;
    m_Controller.Init.phy_itface = PCD_PHY_EMBEDDED;
    m_Controller.Init.dma_enable = 0;
    m_Controller.Init.Sof_enable = 0;
    m_Controller.Init.low_power_enable = 0;
    m_Controller.Init.lpm_enable = 0;
    m_Controller.Init.vbus_sensing_enable = USB_DEVICE_VBUS_SENSING == DEF_ENABLED;
    m_Controller.pData = this;
    auto Fail = [this]()
    {
        CheckResult(HAL_PCD_DeInit(&m_Controller) == HAL_OK);
        return false;
    };
    if(HAL_PCD_Init(&m_Controller) != HAL_OK)
    {
        return Fail();
    }
    NVIC_DisableIRQ(DIGINI_USB_OTG_IRQ);
    if(HAL_PCD_DevDisconnect(&m_Controller) != HAL_OK)
    {
        return Fail();
    }

    // At most 320 words, including all six F7 IN FIFOs; DMA is deliberately disabled.
    const uint16_t TxWords = DIGINI_USB_OTG_ENDPOINT_COUNT <= 6U ? 32U : 24U;
    if(HAL_PCDEx_SetRxFiFo(&m_Controller, 128U) != HAL_OK)
    {
        return Fail();
    }
    for(uint8_t Endpoint = 0; Endpoint < DIGINI_USB_OTG_ENDPOINT_COUNT; ++Endpoint)
    {
        if(HAL_PCDEx_SetTxFiFo(&m_Controller, Endpoint, TxWords) != HAL_OK)
        {
            return Fail();
        }
    }
    return true;
}

void STM32_USB_OTG_Backend::Start(void)
{
    NVIC_ClearPendingIRQ(DIGINI_USB_OTG_IRQ);
    ISR_Init(DIGINI_USB_OTG_IRQ, USB_DEVICE_IRQ_PRIO);
    CheckResult(HAL_PCD_Start(&m_Controller) == HAL_OK);
}

void STM32_USB_OTG_Backend::HandleInterrupt(USB_DeviceEventSink& EventSink)
{
    m_pEventSink = &EventSink;
    HAL_PCD_IRQHandler(&m_Controller);
    EventSink.OnUsbInterruptComplete();
    m_pEventSink = nullptr;
}

void STM32_USB_OTG_Backend::ResetEndpoints(void)
{
    ResetNonControlEndpoints();
    CloseEndpoint(0, USB_DEVICE_DIRECTION_IN);
    CloseEndpoint(0, USB_DEVICE_DIRECTION_OUT);
    SetAddress(0);
    ConfigureEndpoint(0, USB_DEVICE_DIRECTION_IN, USB_DEVICE_ENDPOINT_CONTROL, USB_CONTROL_PACKET_SIZE);
    ConfigureEndpoint(0, USB_DEVICE_DIRECTION_OUT, USB_DEVICE_ENDPOINT_CONTROL, USB_CONTROL_PACKET_SIZE);
    EnableEndpointRx(0, USB_CONTROL_PACKET_SIZE);
}

void STM32_USB_OTG_Backend::ResetNonControlEndpoints(void)
{
    for(uint8_t Endpoint = 1; Endpoint < DIGINI_USB_OTG_ENDPOINT_COUNT; ++Endpoint)
    {
        CloseEndpoint(Endpoint, USB_DEVICE_DIRECTION_IN);
        CloseEndpoint(Endpoint, USB_DEVICE_DIRECTION_OUT);
    }
}

void STM32_USB_OTG_Backend::CloseEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    CheckResult(HAL_PCD_EP_Close(&m_Controller, GetAddress(Endpoint, Direction)) == HAL_OK);
    FlushEndpoint(Endpoint, Direction);
    m_MaxPacketSize[Direction][Endpoint] = 0;
    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        m_TransmitBusy[Endpoint] = false;
    }
    else
    {
        m_ReceiveArmed[Endpoint] = false;
    }
}

void STM32_USB_OTG_Backend::FlushEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    uint8_t Address = GetAddress(Endpoint, Direction);
    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        CheckResult(HAL_PCD_EP_Flush(&m_Controller, Address) == HAL_OK);
    }
    else
    {
        m_ReceiveLength[Endpoint] = 0;
    }
}

void STM32_USB_OTG_Backend::SetAddress(uint8_t Address)
{
    CheckResult(Address <= 127U);
    CheckResult(HAL_PCD_SetAddress(&m_Controller, Address) == HAL_OK);
    m_Address = Address;
}

bool STM32_USB_OTG_Backend::IsAddressed(void) const
{
    return m_Address != 0U;
}

void STM32_USB_OTG_Backend::ConfigureEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction,
    USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize)
{
    uint8_t Address = GetAddress(Endpoint, Direction);
    CheckResult((MaxPacketSize != 0U) && (MaxPacketSize <= USB_CONTROL_PACKET_SIZE) &&
                ((Type == USB_DEVICE_ENDPOINT_CONTROL) || (Type == USB_DEVICE_ENDPOINT_BULK) ||
                 (Type == USB_DEVICE_ENDPOINT_INTERRUPT)));
    CheckResult(HAL_PCD_EP_Open(&m_Controller, Address, MaxPacketSize, uint8_t(Type)) == HAL_OK);
    m_MaxPacketSize[Direction][Endpoint] = MaxPacketSize;
    SetEndpointState(Endpoint, Direction, USB_DEVICE_ENDPOINT_NAK);
}

void STM32_USB_OTG_Backend::SetEndpointState(uint8_t Endpoint, USB_DeviceDirection_e Direction,
    USB_DeviceEndpointState_e State)
{
    uint8_t Address = GetAddress(Endpoint, Direction);
    switch(State)
    {
        case USB_DEVICE_ENDPOINT_DISABLED:
            CloseEndpoint(Endpoint, Direction);
            break;
        case USB_DEVICE_ENDPOINT_STALL:
            CheckResult(HAL_PCD_EP_Abort(&m_Controller, Address) == HAL_OK);
            CheckResult(HAL_PCD_EP_SetStall(&m_Controller, Address) == HAL_OK);
            if(Direction == USB_DEVICE_DIRECTION_IN) { m_TransmitBusy[Endpoint] = false; }
            else { m_ReceiveArmed[Endpoint] = false; }
            break;
        case USB_DEVICE_ENDPOINT_NAK:
            EndpointControl(Endpoint, Direction) |= USB_OTG_DIEPCTL_SNAK;
            break;
        case USB_DEVICE_ENDPOINT_READY:
            EndpointControl(Endpoint, Direction) |= USB_OTG_DIEPCTL_CNAK;
            break;
        default:
            CheckResult(false);
            break;
    }
}

void STM32_USB_OTG_Backend::ClearEndpointHalt(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    CheckResult(HAL_PCD_EP_ClrStall(&m_Controller, GetAddress(Endpoint, Direction)) == HAL_OK);
    SetEndpointState(Endpoint, Direction, USB_DEVICE_ENDPOINT_NAK);
}

bool STM32_USB_OTG_Backend::IsEndpointStalled(uint8_t Endpoint, USB_DeviceDirection_e Direction) const
{
    return (EndpointControl(Endpoint, Direction) & USB_OTG_DIEPCTL_STALL) != 0U;
}

bool STM32_USB_OTG_Backend::IsEndpointTxReady(uint8_t Endpoint) const
{
    (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_IN);
    return !m_TransmitBusy[Endpoint] && (m_MaxPacketSize[USB_DEVICE_DIRECTION_IN][Endpoint] != 0U) &&
           !IsEndpointTxStalled(Endpoint);
}

bool STM32_USB_OTG_Backend::IsEndpointTxStalled(uint8_t Endpoint) const
{
    return IsEndpointStalled(Endpoint, USB_DEVICE_DIRECTION_IN);
}

bool STM32_USB_OTG_Backend::IsEndpointRxBlocked(uint8_t Endpoint) const
{
    (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_OUT);
    return !m_ReceiveArmed[Endpoint] && (m_MaxPacketSize[USB_DEVICE_DIRECTION_OUT][Endpoint] != 0U) &&
           !IsEndpointStalled(Endpoint, USB_DEVICE_DIRECTION_OUT);
}

void STM32_USB_OTG_Backend::EnableEndpointRx(uint8_t Endpoint, uint16_t Capacity)
{
    (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_OUT);
    CheckResult((Capacity <= USB_CONTROL_PACKET_SIZE) &&
                (m_MaxPacketSize[USB_DEVICE_DIRECTION_OUT][Endpoint] != 0U));
    m_ReceiveLength[Endpoint] = 0;
    m_ReceiveArmed[Endpoint] = true;
    CheckResult(HAL_PCD_EP_Receive(&m_Controller, Endpoint, m_ReceiveBuffer[Endpoint], Capacity) == HAL_OK);
}

uint16_t STM32_USB_OTG_Backend::GetEndpointRxLength(uint8_t Endpoint) const
{
    (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_OUT);
    return m_ReceiveLength[Endpoint];
}

void STM32_USB_OTG_Backend::ReadEndpointRx(uint8_t Endpoint, uint8_t* pData, uint16_t Length)
{
    (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_OUT);
    CheckResult((Length <= m_ReceiveLength[Endpoint]) && ((Length == 0U) || (pData != nullptr)));
    if(Length != 0U) { memcpy(pData, m_ReceiveBuffer[Endpoint], Length); }
}

void STM32_USB_OTG_Backend::Transmit(uint8_t Endpoint, const uint8_t* pData, uint16_t Length)
{
    CheckResult(IsEndpointTxReady(Endpoint) &&
                (Length <= m_MaxPacketSize[USB_DEVICE_DIRECTION_IN][Endpoint]) &&
                ((Length == 0U) || (pData != nullptr)));
    if(Length != 0U) { memcpy(m_TransmitBuffer[Endpoint], pData, Length); }
    m_TransmitBusy[Endpoint] = true;
    CheckResult(HAL_PCD_EP_Transmit(&m_Controller, Endpoint | 0x80U, m_TransmitBuffer[Endpoint], Length) == HAL_OK);
}

void STM32_USB_OTG_Backend::Notify(USB_Callback_e Event, uint8_t Endpoint)
{
    CheckResult(m_pEventSink != nullptr);
    switch(Event)
    {
        case USB_CALLBACK_RESET: m_pEventSink->OnUsbBusReset(); break;
        case USB_CALLBACK_SUSPEND: m_pEventSink->OnUsbSuspend(); break;
        case USB_CALLBACK_RESUME: m_pEventSink->OnUsbWakeup(); break;
        case USB_CALLBACK_SETUP:
            CheckResult(HAL_PCD_EP_Abort(&m_Controller, 0x80U) == HAL_OK);
            FlushEndpoint(0, USB_DEVICE_DIRECTION_IN);
            m_TransmitBusy[0] = false;
            m_ReceiveArmed[0] = false;
            m_Controller.IN_ep[0].is_stall = 0;
            m_Controller.OUT_ep[0].is_stall = 0;
            SetEndpointState(0, USB_DEVICE_DIRECTION_IN, USB_DEVICE_ENDPOINT_NAK);
            SetEndpointState(0, USB_DEVICE_DIRECTION_OUT, USB_DEVICE_ENDPOINT_NAK);
            m_pEventSink->OnUsbSetupPacket(reinterpret_cast<const uint8_t*>(m_Controller.Setup));
            break;
        case USB_CALLBACK_DATA_IN:
            (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_IN);
            m_TransmitBusy[Endpoint] = false;
            m_pEventSink->OnUsbEndpointTx(Endpoint);
            break;
        case USB_CALLBACK_DATA_OUT:
            (void)GetAddress(Endpoint, USB_DEVICE_DIRECTION_OUT);
            CheckResult(m_Controller.OUT_ep[Endpoint].xfer_count <= USB_CONTROL_PACKET_SIZE);
            m_ReceiveLength[Endpoint] = uint16_t(m_Controller.OUT_ep[Endpoint].xfer_count);
            m_ReceiveArmed[Endpoint] = false;
            if(Endpoint == 0U)
            {
                m_pEventSink->OnUsbControlOut(m_ReceiveBuffer[0], m_ReceiveLength[0]);
            }
            else
            {
                m_pEventSink->OnUsbEndpointRx(Endpoint);
            }
            break;
        default: CheckResult(false); break;
    }
}

extern "C" void HAL_PCD_ResetCallback(PCD_HandleTypeDef* pController)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_RESET);
}
extern "C" void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef* pController)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_SETUP);
}
extern "C" void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef* pController, uint8_t Endpoint)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_DATA_OUT, Endpoint);
}
extern "C" void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef* pController, uint8_t Endpoint)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_DATA_IN, Endpoint);
}
extern "C" void HAL_PCD_SuspendCallback(PCD_HandleTypeDef* pController)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_SUSPEND);
}
extern "C" void HAL_PCD_ResumeCallback(PCD_HandleTypeDef* pController)
{
    static_cast<STM32_USB_OTG_Backend*>(pController->pData)->Notify(USB_CALLBACK_RESUME);
}

#if (USE_USB_OTG_HS_CODE == DEF_ENABLED)
extern "C" void OTG_HS_IRQHandler(void)
#else
extern "C" void OTG_FS_IRQHandler(void)
#endif
{
    USB_DeviceDriver* pDevice = USB_DeviceDriver::GetActiveDevice();
    if(pDevice == nullptr) { DebugTrap(DIGINI_USB_OTG_IRQ); }
    else { pDevice->IRQHandler(); }
}

#endif
