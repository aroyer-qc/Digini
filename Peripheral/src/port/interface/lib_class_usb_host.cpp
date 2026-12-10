// Copyright(c) 2026 Alain Royer.
// Email: aroyer.qc@gmail.com
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software
// and associated documentation files (the "Software"), to deal in the Software without
// restriction, including without limitation the rights to use, copy, modify, merge, publish,
// distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or
// substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE
// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#include "lib_digini.h"

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_HOST_DRIVER == DEF_ENABLED) && \
    (DIGINI_FATFS_USE_USB_KEY == DEF_ENABLED)

#include "Peripheral/inc/port/interface/lib_usb_otg_port.h"
#if defined(STM32F4xx)
#include "stm32f4xx_hal_hcd.h"
#elif defined(STM32F7xx)
#include "stm32f7xx_hal_hcd.h"
#else
#include "stm32h7xx_hal_hcd.h"
#endif

extern "C" void DebugTrap(int32_t Reason);

namespace
{
    HCD_HandleTypeDef Controller{};
    CUSB* ActiveHost = nullptr;
    USBH_StatusTypeDef LastStatus = USBH_OK;
    bool ControllerInitialized = false;

    USBH_StatusTypeDef ConvertStatus(HAL_StatusTypeDef Status, bool AllowBusy = true)
    {
        if(Status == HAL_OK) { return USBH_OK; }
        if((Status == HAL_BUSY) && AllowBusy) { return USBH_BUSY; }
        LastStatus = USBH_FAIL;
        return USBH_FAIL;
    }

    HCD_HandleTypeDef* GetController(USBH_HandleTypeDef* pHost)
    {
        return static_cast<HCD_HandleTypeDef*>(pHost->pData);
    }

    USBH_HandleTypeDef* GetHost(HCD_HandleTypeDef* pController)
    {
        return static_cast<USBH_HandleTypeDef*>(pController->pData);
    }

    void CheckPipe(USBH_HandleTypeDef* pHost, uint8_t Pipe)
    {
        if((pHost->pData != &Controller) || (Pipe >= Controller.Init.Host_channels))
        {
            DebugTrap(DIGINI_USB_OTG_IRQ);
        }
    }
}

CUSB USB;

CUSB::CUSB(void) : m_Host{}, m_VBUSCallback(nullptr), m_Initialized(false) {}

CUSB::~CUSB(void)
{
    if((ActiveHost == this) && (DeInitialize() != SYS_READY))
    {
        DebugTrap(DIGINI_USB_OTG_IRQ);
    }
}

void CUSB::SetVBUSCallback(USB_HostVBUSCallback_t Callback)
{
    if(ActiveHost == this) { DebugTrap(DIGINI_USB_OTG_IRQ); }
    m_VBUSCallback = Callback;
}

SystemState_e CUSB::DriveVBUS(bool Enable)
{
    SystemState_e Status = m_VBUSCallback ? m_VBUSCallback(Enable) : SYS_INITIALIZATION_FAIL;
    if(Status != SYS_READY) { LastStatus = USBH_FAIL; }
    return Status;
}

SystemState_e CUSB::Initialize(void)
{
    if(m_Initialized) { return SYS_READY; }
    if(ActiveHost != nullptr) { return SYS_BUSY; }
    if(m_VBUSCallback == nullptr)
    {
        m_MSC_HostStatus = USB_MSC_HOST_ERROR;
        return SYS_INITIALIZATION_FAIL;
    }
    ActiveHost = this;
    LastStatus = USBH_OK;
    m_Host = {};
    m_MSC_HostStatus = USB_MSC_DEV_DETACHED;
    NVIC_DisableIRQ(DIGINI_USB_OTG_IRQ);
    bool Success = (DriveVBUS(false) == SYS_READY) &&
                   (USBH_Init(&m_Host, UserEvent, 0) == USBH_OK) &&
                   (LastStatus == USBH_OK) &&
                   (USBH_RegisterClass(&m_Host, USBH_MSC_CLASS) == USBH_OK) &&
                   (USBH_Start(&m_Host) == USBH_OK) && (LastStatus == USBH_OK);
    if(!Success)
    {
        SystemState_e CleanupStatus = DeInitialize();
        m_MSC_HostStatus = USB_MSC_HOST_ERROR;
        return CleanupStatus == SYS_READY ? SYS_DEVICE_ERROR : CleanupStatus;
    }
    m_Initialized = true;
    NVIC_ClearPendingIRQ(DIGINI_USB_OTG_IRQ);
    ISR_Init(DIGINI_USB_OTG_IRQ, USB_HOST_IRQ_PRIO);
    return SYS_READY;
}

SystemState_e CUSB::DeInitialize(void)
{
    if(ActiveHost != this) { return SYS_READY; }
    NVIC_DisableIRQ(DIGINI_USB_OTG_IRQ);
    bool Success = true;
    if((m_Host.pActiveClass != nullptr) && (m_Host.pActiveClass->DeInit != nullptr))
    {
        Success = m_Host.pActiveClass->DeInit(&m_Host) == USBH_OK;
    }
    Success = (USBH_DeInit(&m_Host) == USBH_OK) && Success;
    if(m_Host.pData != nullptr)
    {
        Success = (USBH_LL_DeInit(&m_Host) == USBH_OK) && Success;
    }
    Success = (DriveVBUS(false) == SYS_READY) && Success;
    Success = (LastStatus == USBH_OK) && Success;
    ActiveHost = nullptr;
    m_Initialized = false;
    m_MSC_HostStatus = Success ? USB_MSC_HOST_NO_INIT : USB_MSC_HOST_ERROR;
    return Success ? SYS_READY : SYS_DEVICE_ERROR;
}

USB_MSC_HostStatus_e CUSB::GetStatus(void)
{
    if(m_Initialized && (LastStatus != USBH_OK)) { return USB_MSC_HOST_ERROR; }
    if(m_Initialized && (m_Host.gState == HOST_ABORT_STATE)) { return USB_MSC_DEV_NOT_SUPPORTED; }
    if((m_MSC_HostStatus == USB_MSC_DEV_CONNECTED) && !m_Host.device.is_connected)
    {
        return USB_MSC_DEV_DETACHED;
    }
    return m_MSC_HostStatus;
}

USB_MSC_HostStatus_e CUSB::Process(void)
{
    if(m_Initialized && (USBH_Process(&m_Host) == USBH_FAIL))
    {
        LastStatus = USBH_FAIL;
    }
    return GetStatus();
}

void CUSB::IRQHandler(void)
{
    if(m_Initialized) { HAL_HCD_IRQHandler(&Controller); }
}

void CUSB::UserEvent(USBH_HandleTypeDef* pHost, uint8_t Event)
{
    if((ActiveHost == nullptr) || (ActiveHost->GetUSBH_Handle() != pHost))
    {
        DebugTrap(DIGINI_USB_OTG_IRQ);
        return;
    }
    switch(Event)
    {
        case HOST_USER_CLASS_ACTIVE: ActiveHost->m_MSC_HostStatus = USB_MSC_DEV_CONNECTED; break;
        case HOST_USER_CONNECTION:
        case HOST_USER_DISCONNECTION: ActiveHost->m_MSC_HostStatus = USB_MSC_DEV_DETACHED; break;
        case HOST_USER_UNRECOVERED_ERROR: ActiveHost->m_MSC_HostStatus = USB_MSC_HOST_ERROR; break;
        default: break;
    }
}

extern "C"
{
USBH_StatusTypeDef USBH_LL_Init(USBH_HandleTypeDef* pHost)
{
    Controller = {};
    Controller.Instance = DIGINI_USB_OTG;
    Controller.Init.Host_channels = 8U;
    Controller.Init.speed = HCD_SPEED_FULL;
    Controller.Init.phy_itface = HCD_PHY_EMBEDDED;
    Controller.Init.Sof_enable = 1U;
    Controller.pData = pHost;
    pHost->pData = &Controller;
    USBH_StatusTypeDef Status = ConvertStatus(HAL_HCD_Init(&Controller), false);
    NVIC_DisableIRQ(DIGINI_USB_OTG_IRQ);
    ControllerInitialized = Status == USBH_OK;
    if(ControllerInitialized) { USBH_LL_SetTimer(pHost, HAL_HCD_GetCurrentFrame(&Controller)); }
    return Status;
}

USBH_StatusTypeDef USBH_LL_DeInit(USBH_HandleTypeDef* pHost)
{
    USBH_StatusTypeDef Status = ConvertStatus(HAL_HCD_DeInit(GetController(pHost)), false);
    ControllerInitialized = false;
    return Status;
}
USBH_StatusTypeDef USBH_LL_Start(USBH_HandleTypeDef* pHost)
{
    return ConvertStatus(HAL_HCD_Start(GetController(pHost)), false);
}
USBH_StatusTypeDef USBH_LL_Stop(USBH_HandleTypeDef* pHost)
{
    return ControllerInitialized ? ConvertStatus(HAL_HCD_Stop(GetController(pHost)), false) : USBH_OK;
}
USBH_SpeedTypeDef USBH_LL_GetSpeed(USBH_HandleTypeDef* pHost)
{
    uint32_t Speed = HAL_HCD_GetCurrentSpeed(GetController(pHost));
    // HPRT.PSPD encodes FS and LS separately, unlike the HCD initialization speed.
    switch(Speed)
    {
        case 0U: return USBH_SPEED_HIGH;
        case 2U: return USBH_SPEED_LOW;
        case 1U: return USBH_SPEED_FULL;
        default: DebugTrap(DIGINI_USB_OTG_IRQ); return USBH_SPEED_FULL;
    }
}
USBH_StatusTypeDef USBH_LL_ResetPort(USBH_HandleTypeDef* pHost)
{
    return ConvertStatus(HAL_HCD_ResetPort(GetController(pHost)));
}
uint32_t USBH_LL_GetLastXferSize(USBH_HandleTypeDef* pHost, uint8_t Pipe)
{
    CheckPipe(pHost, Pipe);
    return HAL_HCD_HC_GetXferCount(GetController(pHost), Pipe);
}
USBH_StatusTypeDef USBH_LL_OpenPipe(USBH_HandleTypeDef* pHost, uint8_t Pipe, uint8_t Endpoint,
    uint8_t Address, uint8_t Speed, uint8_t Type, uint16_t MaxPacketSize)
{
    CheckPipe(pHost, Pipe);
    return ConvertStatus(HAL_HCD_HC_Init(GetController(pHost), Pipe, Endpoint, Address, Speed, Type, MaxPacketSize));
}
USBH_StatusTypeDef USBH_LL_ClosePipe(USBH_HandleTypeDef* pHost, uint8_t Pipe)
{
    CheckPipe(pHost, Pipe);
    return ConvertStatus(HAL_HCD_HC_Halt(GetController(pHost), Pipe));
}
USBH_StatusTypeDef USBH_LL_ActivatePipe(USBH_HandleTypeDef* pHost, uint8_t Pipe)
{
    CheckPipe(pHost, Pipe);
    // The OTG controller activates a channel when the request is submitted.
    return USBH_OK;
}
USBH_StatusTypeDef USBH_LL_SubmitURB(USBH_HandleTypeDef* pHost, uint8_t Pipe, uint8_t Direction,
    uint8_t Type, uint8_t Token, uint8_t* pBuffer, uint16_t Length, uint8_t DoPing)
{
    CheckPipe(pHost, Pipe);
    return ConvertStatus(HAL_HCD_HC_SubmitRequest(GetController(pHost), Pipe, Direction, Type,
                                               Token, pBuffer, Length, DoPing));
}
USBH_URBStateTypeDef USBH_LL_GetURBState(USBH_HandleTypeDef* pHost, uint8_t Pipe)
{
    CheckPipe(pHost, Pipe);
    return static_cast<USBH_URBStateTypeDef>(HAL_HCD_HC_GetURBState(GetController(pHost), Pipe));
}
USBH_StatusTypeDef USBH_LL_DriverVBUS(USBH_HandleTypeDef* pHost, uint8_t State)
{
    if((ActiveHost == nullptr) || (ActiveHost->GetUSBH_Handle() != pHost)) { return USBH_FAIL; }
    return ActiveHost->DriveVBUS(State != 0U) == SYS_READY ? USBH_OK : USBH_FAIL;
}
USBH_StatusTypeDef USBH_LL_SetToggle(USBH_HandleTypeDef* pHost, uint8_t Pipe, uint8_t Toggle)
{
    CheckPipe(pHost, Pipe);
    HCD_HCTypeDef& Channel = GetController(pHost)->hc[Pipe];
    if(Channel.ep_is_in) { Channel.toggle_in = Toggle; }
    else { Channel.toggle_out = Toggle; }
    return USBH_OK;
}
uint8_t USBH_LL_GetToggle(USBH_HandleTypeDef* pHost, uint8_t Pipe)
{
    CheckPipe(pHost, Pipe);
    const HCD_HCTypeDef& Channel = GetController(pHost)->hc[Pipe];
    return uint8_t(Channel.ep_is_in ? Channel.toggle_in : Channel.toggle_out);
}
void USBH_Delay(uint32_t Delay) { LIB_Delay_mSec(Delay); }
void HAL_HCD_SOF_Callback(HCD_HandleTypeDef* pController) { USBH_LL_IncTimer(GetHost(pController)); }
void HAL_HCD_Connect_Callback(HCD_HandleTypeDef* pController) { USBH_LL_Connect(GetHost(pController)); }
void HAL_HCD_Disconnect_Callback(HCD_HandleTypeDef* pController) { USBH_LL_Disconnect(GetHost(pController)); }
void HAL_HCD_PortEnabled_Callback(HCD_HandleTypeDef* pController) { USBH_LL_PortEnabled(GetHost(pController)); }
void HAL_HCD_PortDisabled_Callback(HCD_HandleTypeDef* pController) { USBH_LL_PortDisabled(GetHost(pController)); }

#if (USE_USB_OTG_HS_CODE == DEF_ENABLED)
void OTG_HS_IRQHandler(void)
#else
void OTG_FS_IRQHandler(void)
#endif
{
    if(ActiveHost == nullptr) { DebugTrap(DIGINI_USB_OTG_IRQ); }
    else { ActiveHost->IRQHandler(); }
}
}

#endif
