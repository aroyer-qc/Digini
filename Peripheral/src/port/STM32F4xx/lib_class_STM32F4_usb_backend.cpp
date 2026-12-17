//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32F4_usb_backend.cpp
//
//-------------------------------------------------------------------------------------------------
//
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
//
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
// Include file(s)
//-------------------------------------------------------------------------------------------------

#include "./lib_digini.h"

//-------------------------------------------------------------------------------------------------

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && defined(STM32F4xx)

extern "C" void DebugTrap(int32_t Reason);

//-------------------------------------------------------------------------------------------------
//
// Function:       STM32F4_USB_OTG_FS_Backend
//
// Parameter(s):   void
// Return:         N/A
//
// Description:    Initialize endpoint ownership and packet storage.
//
//-------------------------------------------------------------------------------------------------
STM32F4_USB_OTG_FS_Backend::STM32F4_USB_OTG_FS_Backend(void)
{
    memset(m_ReceiveArmed, 0, sizeof(m_ReceiveArmed));
    memset(m_TransmitBusy, 0, sizeof(m_TransmitBusy));
    memset(m_ReceiveLength, 0, sizeof(m_ReceiveLength));
    memset(m_MaxPacketSize, 0, sizeof(m_MaxPacketSize));
    memset(m_ReceiveBuffer, 0, sizeof(m_ReceiveBuffer));
    memset(m_Setup, 0, sizeof(m_Setup));
}

//-------------------------------------------------------------------------------------------------
//
// Function:       Device
//
// Parameter(s):   void
// Return:         Device register bank
//
// Description:    Locate the device registers within the OTG FS controller.
//
//-------------------------------------------------------------------------------------------------
USB_OTG_DeviceTypeDef* STM32F4_USB_OTG_FS_Backend::Device(void) const
{
    return reinterpret_cast<USB_OTG_DeviceTypeDef*>(USB_OTG_FS_PERIPH_BASE + USB_OTG_DEVICE_BASE);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       InEndpoint
//
// Parameter(s):   Endpoint - endpoint number
// Return:         IN endpoint register bank
//
// Description:    Locate an IN endpoint within the OTG FS controller.
//
//-------------------------------------------------------------------------------------------------
USB_OTG_INEndpointTypeDef* STM32F4_USB_OTG_FS_Backend::InEndpoint(uint8_t Endpoint) const
{
    return reinterpret_cast<USB_OTG_INEndpointTypeDef*>(USB_OTG_FS_PERIPH_BASE + USB_OTG_IN_ENDPOINT_BASE + Endpoint * USB_OTG_EP_REG_SIZE);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       OutEndpoint
//
// Parameter(s):   Endpoint - endpoint number
// Return:         OUT endpoint register bank
//
// Description:    Locate an OUT endpoint within the OTG FS controller.
//
//-------------------------------------------------------------------------------------------------
USB_OTG_OUTEndpointTypeDef* STM32F4_USB_OTG_FS_Backend::OutEndpoint(uint8_t Endpoint) const
{
    return reinterpret_cast<USB_OTG_OUTEndpointTypeDef*>(USB_OTG_FS_PERIPH_BASE + USB_OTG_OUT_ENDPOINT_BASE + Endpoint * USB_OTG_EP_REG_SIZE);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       Fifo
//
// Parameter(s):   Endpoint - FIFO number
// Return:         FIFO data port
//
// Description:    Locate a transmit FIFO or the shared receive FIFO at index zero.
//
//-------------------------------------------------------------------------------------------------
volatile uint32_t* STM32F4_USB_OTG_FS_Backend::Fifo(uint8_t Endpoint) const
{
    return reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_PERIPH_BASE + USB_OTG_FIFO_BASE + Endpoint * USB_OTG_FIFO_SIZE);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       WaitRegister
//
// Parameter(s):   Register, Mask, Set - register bits and requested state
// Return:         true when the bits reach the requested state
//
// Description:    Bound controller reset, endpoint-disable, and FIFO-flush waits.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::WaitRegister(volatile uint32_t& Register, uint32_t Mask, bool Set) const
{
    for(uint32_t Retry = 0; Retry < 10000;  Retry++)
    {
        if(((Register & Mask) != 0) == Set)
        {
            return true;
        }

        LIB_Delay_uSec(1);
    }
    return false;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       CheckResult
//
// Parameter(s):   Success - controller operation result
// Return:         void
//
// Description:    Trap controller errors in the void backend contract.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::CheckResult(bool Success) const
{
    if(Success == false)
    {
        DebugTrap(OTG_FS_IRQn);
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ReadUniqueId
//
// Parameter(s):   pWords - destination for three unique-ID words
// Return:         void
//
// Description:    Read the STM32F4 device identifier used by USB serial descriptors.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ReadUniqueId(uint32_t* pWords) const
{
    const volatile uint32_t* pId = reinterpret_cast<const volatile uint32_t*>(UID_BASE);
    
	for(uint8_t Index = 0; Index < 3;  Index++)
    {
        pWords[Index] = pId[Index];
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       Initialize
//
// Parameter(s):   void
// Return:         true when the disconnected FS controller is ready
//
// Description:    Enable the internal PHY, reset the core, and partition its 320 FIFO words.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::Initialize(void)
{
    NVIC_DisableIRQ(OTG_FS_IRQn);
    RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
    (void)RCC->AHB2ENR;
    RCC->AHB2RSTR |= RCC_AHB2RSTR_OTGFSRST;
    RCC->AHB2RSTR &= ~RCC_AHB2RSTR_OTGFSRST;

    USB_OTG_FS->GAHBCFG = 0;
    USB_OTG_FS->GUSBCFG = USB_OTG_GUSBCFG_PHYSEL;

    if(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_AHBIDL, true) == false)
    {
        return false;
    }

    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_CSRST;
    
	if(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_CSRST, false) == false)
    {
        return false;
    }

    LIB_Delay_uSec(10);
    USB_OTG_FS->GUSBCFG = USB_OTG_GUSBCFG_PHYSEL | USB_OTG_GUSBCFG_FDMOD | (6 << USB_OTG_GUSBCFG_TRDT_Pos);
    LIB_Delay_mSec(25);
    *reinterpret_cast<volatile uint32_t*>(USB_OTG_FS_PERIPH_BASE + USB_OTG_PCGCCTL_BASE) = 0;
    Device()->DCTL = USB_OTG_DCTL_SDIS;
    Device()->DCFG = USB_OTG_DCFG_DSPD;

#if (USB_DEVICE_VBUS_SENSING == DEF_ENABLED)
    USB_OTG_FS->GCCFG = USB_OTG_GCCFG_PWRDWN | USB_OTG_GCCFG_VBUSBSEN;
#else
    USB_OTG_FS->GCCFG = USB_OTG_GCCFG_PWRDWN | USB_OTG_GCCFG_NOVBUSSENS;
#endif
  
    USB_OTG_FS->GRXFSIZ = 128; 
    USB_OTG_FS->DIEPTXF0_HNPTXFSIZ = (48 << 16) | 128; 
  
    for(uint8_t Endpoint = 1; Endpoint < USB_ENDPOINT_COUNT; Endpoint++)
    {
        USB_OTG_FS->DIEPTXF[Endpoint - 1U] = (48 << 16) | (128 + 48 * Endpoint);
    }
	
    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_TXFFLSH | (0x10 << USB_OTG_GRSTCTL_TXFNUM_Pos);
	
    if(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_TXFFLSH, false) == false)
    {
        return false;
    }

    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_RXFFLSH;
    
	if(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_RXFFLSH, false) == false)
    {
        return false;
    }

    Device()->DIEPMSK = USB_OTG_DIEPMSK_XFRCM;
    Device()->DOEPMSK = USB_OTG_DOEPMSK_XFRCM | USB_OTG_DOEPMSK_STUPM;
    Device()->DAINTMSK = 0;
    Device()->DIEPEMPMSK = 0;
    USB_OTG_FS->GINTSTS = 0xFFFFFFFF; 
    USB_OTG_FS->GINTMSK = USB_OTG_GINTMSK_USBRST | USB_OTG_GINTMSK_ENUMDNEM | USB_OTG_GINTMSK_RXFLVLM | USB_OTG_GINTMSK_IEPINT | USB_OTG_GINTMSK_OEPINT | USB_OTG_GINTMSK_USBSUSPM | USB_OTG_GINTMSK_WUIM;
    return true;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       Start
//
// Parameter(s):   void
// Return:         void
//
// Description:    Enable the RTOS-compatible USB interrupt and connect the FS pull-up.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::Start(void)
{
    NVIC_ClearPendingIRQ(OTG_FS_IRQn);
    ISR_Init(OTG_FS_IRQn, USB_DEVICE_IRQ_PRIO);
    USB_OTG_FS->GAHBCFG |= USB_OTG_GAHBCFG_GINT;
    Device()->DCTL &= ~USB_OTG_DCTL_SDIS;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       DisableEndpoint
//
// Parameter(s):   Endpoint, Direction - endpoint to stop
// Return:         void
//
// Description:    Stop an active endpoint before replacing its transfer or configuration.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::DisableEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);

    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        USB_OTG_INEndpointTypeDef* pEndpoint = InEndpoint(Endpoint);

        if((pEndpoint->DIEPCTL & USB_OTG_DIEPCTL_EPENA) != 0)
        {
            pEndpoint->DIEPCTL |= USB_OTG_DIEPCTL_SNAK | USB_OTG_DIEPCTL_EPDIS;
            CheckResult(WaitRegister(pEndpoint->DIEPINT, USB_OTG_DIEPINT_EPDISD, true));
        }

        pEndpoint->DIEPINT = 0xFFFFFFFF; 
        m_TransmitBusy[Endpoint] = false;
    }
    else
    {
        USB_OTG_OUTEndpointTypeDef* pEndpoint = OutEndpoint(Endpoint);

        if((pEndpoint->DOEPCTL & USB_OTG_DOEPCTL_EPENA) != 0)
        {
            Device()->DCTL |= USB_OTG_DCTL_SGONAK;
            CheckResult(WaitRegister(USB_OTG_FS->GINTSTS, USB_OTG_GINTSTS_BOUTNAKEFF, true));
            pEndpoint->DOEPCTL |= USB_OTG_DOEPCTL_SNAK | USB_OTG_DOEPCTL_EPDIS;
            CheckResult(WaitRegister(pEndpoint->DOEPINT, USB_OTG_DOEPINT_EPDISD, true));
            Device()->DCTL |= USB_OTG_DCTL_CGONAK;
        }

        pEndpoint->DOEPINT = 0xFFFFFFFF; 
        m_ReceiveArmed[Endpoint] = false;
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ResetEndpoints
//
// Parameter(s):   void
// Return:         void
//
// Description:    Clear bus-reset state and reopen both control endpoint directions.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ResetEndpoints(void)
{
    Device()->DAINTMSK = 0;
    Device()->DCTL &= ~USB_OTG_DCTL_RWUSIG;
    SetAddress(0);

    for(uint8_t Endpoint = 0; Endpoint < USB_ENDPOINT_COUNT; Endpoint++)
    {
        InEndpoint(Endpoint)->DIEPCTL = USB_OTG_DIEPCTL_SNAK;
        OutEndpoint(Endpoint)->DOEPCTL = USB_OTG_DOEPCTL_SNAK;
        InEndpoint(Endpoint)->DIEPINT  = 0xFFFFFFFF; 
        OutEndpoint(Endpoint)->DOEPINT = 0xFFFFFFFF; 
        m_ReceiveArmed[Endpoint] = false;
        m_TransmitBusy[Endpoint] = false;
        m_ReceiveLength[Endpoint] = 0;
        m_MaxPacketSize[0][Endpoint] = 0;
        m_MaxPacketSize[1][Endpoint] = 0;
    }

    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_TXFFLSH | (0x10 << USB_OTG_GRSTCTL_TXFNUM_Pos);
    CheckResult(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_TXFFLSH, false));
    USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_RXFFLSH;
    CheckResult(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_RXFFLSH, false));
    ConfigureEndpoint(0, USB_DEVICE_DIRECTION_IN, USB_DEVICE_ENDPOINT_CONTROL, USB_CONTROL_PACKET_SIZE);
    ConfigureEndpoint(0, USB_DEVICE_DIRECTION_OUT, USB_DEVICE_ENDPOINT_CONTROL, USB_CONTROL_PACKET_SIZE);
    ArmSetup();
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ResetNonControlEndpoints
//
// Parameter(s):   void
// Return:         void
//
// Description:    Release all data endpoints while preserving the control pipe.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ResetNonControlEndpoints(void)
{
    for(uint8_t Endpoint = 1; Endpoint < USB_ENDPOINT_COUNT; Endpoint++)
    {
        CloseEndpoint(Endpoint, USB_DEVICE_DIRECTION_IN);
        CloseEndpoint(Endpoint, USB_DEVICE_DIRECTION_OUT);
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ConfigureEndpoint
//
// Parameter(s):   Endpoint, Direction, Type, MaxPacketSize - endpoint configuration
// Return:         void
//
// Description:    Configure a standalone FS control, bulk, or interrupt endpoint.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ConfigureEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction, USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize)
{
    CheckResult((Endpoint < USB_ENDPOINT_COUNT) && (MaxPacketSize != 0) &&
        (MaxPacketSize <= USB_CONTROL_PACKET_SIZE) && (Type != USB_DEVICE_ENDPOINT_ISOCHRONOUS) &&
                ((Endpoint != 0) || ((Type == USB_DEVICE_ENDPOINT_CONTROL) &&(MaxPacketSize == USB_CONTROL_PACKET_SIZE))));
    uint32_t Control = USB_OTG_DIEPCTL_USBAEP | USB_OTG_DIEPCTL_SNAK;
    
	if(Endpoint != 0)
    {
        Control |= MaxPacketSize | (static_cast<uint32_t>(Type) << USB_OTG_DIEPCTL_EPTYP_Pos) | USB_OTG_DIEPCTL_SD0PID_SEVNFRM;
    }

    m_MaxPacketSize[Direction][Endpoint] = MaxPacketSize;

    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        InEndpoint(Endpoint)->DIEPCTL = Control | (Endpoint << USB_OTG_DIEPCTL_TXFNUM_Pos);
        InEndpoint(Endpoint)->DIEPINT = 0xFFFFFFFF; 
        m_TransmitBusy[Endpoint] = false;
        Device()->DAINTMSK |= 1 << Endpoint;
    }
    else
    {
        OutEndpoint(Endpoint)->DOEPCTL = Control;
        OutEndpoint(Endpoint)->DOEPINT = 0xFFFFFFFF; 
        m_ReceiveArmed[Endpoint] = false;
        Device()->DAINTMSK |= 1 << (Endpoint + 16);
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       CloseEndpoint
//
// Parameter(s):   Endpoint, Direction - endpoint to close
// Return:         void
//
// Description:    Disable an endpoint and remove it from the device interrupt mask.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::CloseEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    DisableEndpoint(Endpoint, Direction);
    FlushEndpoint(Endpoint, Direction);
    m_MaxPacketSize[Direction][Endpoint] = 0;

    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        InEndpoint(Endpoint)->DIEPCTL &= ~USB_OTG_DIEPCTL_USBAEP;
        Device()->DAINTMSK &= ~(1 << Endpoint);
    }
    else
    {
        OutEndpoint(Endpoint)->DOEPCTL &= ~USB_OTG_DOEPCTL_USBAEP;
        Device()->DAINTMSK &= ~(1 << (Endpoint + 16));
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       FlushEndpoint
//
// Parameter(s):   Endpoint, Direction - endpoint to flush
// Return:         void
//
// Description:    Discard a stopped IN FIFO or the staged OUT packet without flushing other OUTs.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::FlushEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);

    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        USB_OTG_FS->GRSTCTL = USB_OTG_GRSTCTL_TXFFLSH | (Endpoint << USB_OTG_GRSTCTL_TXFNUM_Pos);
        CheckResult(WaitRegister(USB_OTG_FS->GRSTCTL, USB_OTG_GRSTCTL_TXFFLSH, false));
    }
    else
    {
        m_ReceiveLength[Endpoint] = 0;
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       SetAddress
//
// Parameter(s):   Address - USB device address
// Return:         void
//
// Description:    Program the device address used after SET_ADDRESS status completion.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::SetAddress(uint8_t Address)
{
    Device()->DCFG = (Device()->DCFG & ~USB_OTG_DCFG_DAD) | (static_cast<uint32_t>(Address) << USB_OTG_DCFG_DAD_Pos);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       IsAddressed
//
// Parameter(s):   void
// Return:         true when the device has a nonzero address
//
// Description:    Report whether enumeration assigned an address.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::IsAddressed(void) const
{
    return (Device()->DCFG & USB_OTG_DCFG_DAD) != 0; 
}

//-------------------------------------------------------------------------------------------------
//
// Function:       SetEndpointState
//
// Parameter(s):   Endpoint, Direction, State - requested handshake state
// Return:         void
//
// Description:    Set an endpoint handshake without scheduling a new transfer.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::SetEndpointState(uint8_t Endpoint, USB_DeviceDirection_e Direction, USB_DeviceEndpointState_e State)
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);

    if(State == USB_DEVICE_ENDPOINT_DISABLED)
    {
        CloseEndpoint(Endpoint, Direction);
        return;
    }

    if(State == USB_DEVICE_ENDPOINT_STALL)
    {
        DisableEndpoint(Endpoint, Direction);
        FlushEndpoint(Endpoint, Direction);
    }

    volatile uint32_t& Control = (Direction == USB_DEVICE_DIRECTION_IN) ? InEndpoint(Endpoint)->DIEPCTL : OutEndpoint(Endpoint)->DOEPCTL;

    if(State == USB_DEVICE_ENDPOINT_STALL)
    {
        Control |= USB_OTG_DIEPCTL_STALL;

        if((Endpoint == 0) && (Direction == USB_DEVICE_DIRECTION_OUT))
        {
            ArmSetup();
        }
    }
    else
    {
        Control |= (State == USB_DEVICE_ENDPOINT_NAK) ? USB_OTG_DIEPCTL_SNAK : USB_OTG_DIEPCTL_CNAK;
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ClearEndpointHalt
//
// Parameter(s):   Endpoint, Direction - halted endpoint
// Return:         void
//
// Description:    Clear STALL, restore DATA0, and leave the endpoint paused for its class.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ClearEndpointHalt(uint8_t Endpoint, USB_DeviceDirection_e Direction)
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);
    volatile uint32_t& Control = (Direction == USB_DEVICE_DIRECTION_IN) ? InEndpoint(Endpoint)->DIEPCTL : OutEndpoint(Endpoint)->DOEPCTL;
    Control = (Control & ~USB_OTG_DIEPCTL_STALL) | USB_OTG_DIEPCTL_SNAK | ((Endpoint != 0) ? USB_OTG_DIEPCTL_SD0PID_SEVNFRM : 0);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       IsEndpointStalled
//
// Parameter(s):   Endpoint, Direction - endpoint to inspect
// Return:         true while STALL is set
//
// Description:    Report the hardware halt state.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::IsEndpointStalled(uint8_t Endpoint, USB_DeviceDirection_e Direction) const
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);
    uint32_t Control = (Direction == USB_DEVICE_DIRECTION_IN) ? InEndpoint(Endpoint)->DIEPCTL : OutEndpoint(Endpoint)->DOEPCTL;
    return (Control & USB_OTG_DIEPCTL_STALL) != 0; 
}

//-------------------------------------------------------------------------------------------------
//
// Function:       IsEndpointTxReady
//
// Parameter(s):   Endpoint - IN endpoint number
// Return:         true when the endpoint can accept a packet
//
// Description:    Check software transfer ownership and hardware endpoint activation.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::IsEndpointTxReady(uint8_t Endpoint) const
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);
    return (m_TransmitBusy[Endpoint] == false) && (m_MaxPacketSize[USB_DEVICE_DIRECTION_IN][Endpoint] != 0) && (IsEndpointTxStalled(Endpoint) == false);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       IsEndpointTxStalled
//
// Parameter(s):   Endpoint - IN endpoint number
// Return:         true while IN is halted
//
// Description:    Report the transmit endpoint STALL bit.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::IsEndpointTxStalled(uint8_t Endpoint) const
{
    return IsEndpointStalled(Endpoint, USB_DEVICE_DIRECTION_IN);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       IsEndpointRxBlocked
//
// Parameter(s):   Endpoint - OUT endpoint number
// Return:         true when an open, unhalted OUT endpoint is not armed
//
// Description:    Expose receive flow control to the shared USB classes.
//
//-------------------------------------------------------------------------------------------------
bool STM32F4_USB_OTG_FS_Backend::IsEndpointRxBlocked(uint8_t Endpoint) const
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);
    return (m_ReceiveArmed[Endpoint] == false) && (m_MaxPacketSize[USB_DEVICE_DIRECTION_OUT][Endpoint] != 0) && (IsEndpointStalled(Endpoint, USB_DEVICE_DIRECTION_OUT) == false);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ArmSetup
//
// Parameter(s):   void
// Return:         void
//
// Description:    Prepare endpoint zero to receive up to three consecutive SETUP packets.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ArmSetup(void)
{
    OutEndpoint(0)->DOEPTSIZ = (3 << USB_OTG_DOEPTSIZ_STUPCNT_Pos) | (1 << USB_OTG_DOEPTSIZ_PKTCNT_Pos) | 24;
    OutEndpoint(0)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
    m_ReceiveArmed[0] = true;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       EnableEndpointRx
//
// Parameter(s):   Endpoint, Capacity - receive endpoint and maximum expected byte count
// Return:         void
//
// Description:    Arm one full hardware packet while retaining a bounded software destination.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::EnableEndpointRx(uint8_t Endpoint, uint16_t Capacity)
{
    CheckResult((Endpoint < USB_ENDPOINT_COUNT) && (Capacity <= USB_CONTROL_PACKET_SIZE) && (m_MaxPacketSize[USB_DEVICE_DIRECTION_OUT][Endpoint] != 0));
    m_ReceiveLength[Endpoint] = 0;
    uint32_t Size = (1 << USB_OTG_DOEPTSIZ_PKTCNT_Pos) | m_MaxPacketSize[USB_DEVICE_DIRECTION_OUT][Endpoint];
    
	if(Endpoint == 0)
    {
        Size |= 3 << USB_OTG_DOEPTSIZ_STUPCNT_Pos;
    }

    OutEndpoint(Endpoint)->DOEPTSIZ = Size;
    m_ReceiveArmed[Endpoint] = true;
    OutEndpoint(Endpoint)->DOEPCTL |= USB_OTG_DOEPCTL_EPENA | USB_OTG_DOEPCTL_CNAK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       GetEndpointRxLength
//
// Parameter(s):   Endpoint - OUT endpoint number
// Return:         Received packet byte count
//
// Description:    Return the last packet length captured from the receive status queue.
//
//-------------------------------------------------------------------------------------------------
uint16_t STM32F4_USB_OTG_FS_Backend::GetEndpointRxLength(uint8_t Endpoint) const
{
    CheckResult(Endpoint < USB_ENDPOINT_COUNT);
    return m_ReceiveLength[Endpoint];
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ReadEndpointRx
//
// Parameter(s):   Endpoint, pData, Length - received packet and destination
// Return:         void
//
// Description:    Copy a completed packet from backend-owned storage.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ReadEndpointRx(uint8_t Endpoint, uint8_t* pData, uint16_t Length)
{
    CheckResult((Endpoint < USB_ENDPOINT_COUNT) && (Length <= m_ReceiveLength[Endpoint]) && ((Length == 0) || (pData != nullptr)));
    
	if(Length != 0)
    {
        memcpy(pData, m_ReceiveBuffer[Endpoint], Length);
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       Transmit
//
// Parameter(s):   Endpoint, pData, Length - IN packet to transmit
// Return:         void
//
// Description:    Copy a packet into its dedicated hardware FIFO without reading past its end.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::Transmit(uint8_t Endpoint, const uint8_t* pData, uint16_t Length)
{
    CheckResult((Endpoint < USB_ENDPOINT_COUNT)       &&
	            (IsEndpointTxReady(Endpoint) == true) &&
        (Length <= m_MaxPacketSize[USB_DEVICE_DIRECTION_IN][Endpoint]) &&
                ((Length == 0) || (pData != nullptr)));
    CheckResult((InEndpoint(Endpoint)->DTXFSTS & 0xFFFF) >= static_cast<uint32_t>((Length + 3) / 4));
    InEndpoint(Endpoint)->DIEPINT = USB_OTG_DIEPINT_XFRC;
    InEndpoint(Endpoint)->DIEPTSIZ = (1 << USB_OTG_DIEPTSIZ_PKTCNT_Pos) | Length;
    m_TransmitBusy[Endpoint] = true;
    InEndpoint(Endpoint)->DIEPCTL |= USB_OTG_DIEPCTL_EPENA | USB_OTG_DIEPCTL_CNAK;
	
    for(size_t Offset = 0; Offset < Length; Offset += 4)
    {
        uint32_t Word = 0;
        size_t Count = (Length - Offset < 4) ? Length - Offset : 4; 
        memcpy(&Word, pData + Offset, Count);
        *Fifo(Endpoint) = Word;
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       ReceivePacket
//
// Parameter(s):   void
// Return:         void
//
// Description:    Drain one receive-status entry and retain SETUP or OUT bytes until completion.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::ReceivePacket(void)
{
    uint32_t Status = USB_OTG_FS->GRXSTSP;
    uint8_t Endpoint = static_cast<uint8_t>(Status & USB_OTG_GRXSTSP_EPNUM);
    uint16_t Length = static_cast<uint16_t>((Status & USB_OTG_GRXSTSP_BCNT) >> USB_OTG_GRXSTSP_BCNT_Pos);
    uint8_t PacketStatus = static_cast<uint8_t>((Status & USB_OTG_GRXSTSP_PKTSTS) >> USB_OTG_GRXSTSP_PKTSTS_Pos);
    bool Setup = (PacketStatus == 6);
    bool Data = (PacketStatus == 2);
    bool Valid = (Endpoint < USB_ENDPOINT_COUNT) && ((Setup && (Endpoint == 0) && (Length == sizeof(m_Setup))) || (Data && (Length <= USB_CONTROL_PACKET_SIZE)));

    for(size_t Offset = 0; Offset < Length; Offset += 4)
    {
        uint32_t Word = *Fifo(0);

        if(Valid == true)
        {
            size_t Count = (Length - Offset < 4) ? Length - Offset : 4; 
            uint8_t* pDestination = Setup ? m_Setup : m_ReceiveBuffer[Endpoint];
            memcpy(pDestination + Offset, &Word, Count);
        }
    }
    CheckResult((Length == 0) || (Valid == true));
    
	if((Data == true) && (Valid == true))
    {
        m_ReceiveLength[Endpoint] = Length;
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       HandleOutInterrupt
//
// Parameter(s):   EventSink - shared device event receiver
// Return:         void
//
// Description:    Publish completed OUT packets and cancel an old control IN on a new SETUP.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::HandleOutInterrupt(USB_DeviceEventSink& EventSink)
{
    uint32_t Pending = (Device()->DAINT & Device()->DAINTMSK) >> 16;

    for(uint8_t Endpoint = 0; Endpoint < USB_ENDPOINT_COUNT; Endpoint++)
    {
        if((Pending & (1 << Endpoint)) == 0)
        {
            continue;
        }

        uint32_t Status = OutEndpoint(Endpoint)->DOEPINT & Device()->DOEPMSK;
        OutEndpoint(Endpoint)->DOEPINT = Status;

		if((Endpoint == 0) && ((Status & USB_OTG_DOEPINT_STUP) != 0))
        {
            DisableEndpoint(0, USB_DEVICE_DIRECTION_IN);
            FlushEndpoint(0, USB_DEVICE_DIRECTION_IN);
            InEndpoint(0)->DIEPCTL &= ~USB_OTG_DIEPCTL_STALL;
            OutEndpoint(0)->DOEPCTL &= ~USB_OTG_DOEPCTL_STALL;
            m_ReceiveArmed[0] = false;
            EventSink.OnUsbSetupPacket(m_Setup);

            if(m_ReceiveArmed[0] == false)
            {
                ArmSetup();
            }
        }
        else if((Status & USB_OTG_DOEPINT_XFRC) != 0)
        {
            m_ReceiveArmed[Endpoint] = false;
            
			if(Endpoint == 0)
            {
                EventSink.OnUsbControlOut(m_ReceiveBuffer[0], m_ReceiveLength[0]);
                if(m_ReceiveArmed[0] == false)
                {
                    ArmSetup();
                }
            }
            else
            {
                EventSink.OnUsbEndpointRx(Endpoint);
            }
        }
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       HandleInInterrupt
//
// Parameter(s):   EventSink - shared device event receiver
// Return:         void
//
// Description:    Release completed IN transfers before allowing the class to queue another packet.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::HandleInInterrupt(USB_DeviceEventSink& EventSink)
{
    uint32_t Pending = Device()->DAINT & Device()->DAINTMSK;

	for(uint8_t Endpoint = 0; Endpoint < USB_ENDPOINT_COUNT; Endpoint++)
    {
        if((Pending & (1 << Endpoint)) != 0)
        {
            uint32_t Status = InEndpoint(Endpoint)->DIEPINT & Device()->DIEPMSK;
            InEndpoint(Endpoint)->DIEPINT = Status;

			if((Status & USB_OTG_DIEPINT_XFRC) != 0)
            {
                m_TransmitBusy[Endpoint] = false;
                EventSink.OnUsbEndpointTx(Endpoint);

                if((Endpoint == 0) && (m_ReceiveArmed[0] == false))
                {
                    ArmSetup();
                }
            }
        }
    }
}

//-------------------------------------------------------------------------------------------------
//
// Function:       HandleInterrupt
//
// Parameter(s):   EventSink - shared device event receiver
// Return:         void
//
// Description:    Translate OTG FS reset, receive, completion, suspend, and resume events.
//
//-------------------------------------------------------------------------------------------------
void STM32F4_USB_OTG_FS_Backend::HandleInterrupt(USB_DeviceEventSink& EventSink)
{
    uint32_t Pending = USB_OTG_FS->GINTSTS & USB_OTG_FS->GINTMSK;

    if((Pending & USB_OTG_GINTSTS_USBRST) != 0)
    {
        USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_USBRST;
        EventSink.OnUsbBusReset();
        EventSink.OnUsbInterruptComplete();
        return;
    }

    if((Pending & USB_OTG_GINTSTS_ENUMDNE) != 0)
    {
        CheckResult((Device()->DSTS & USB_OTG_DSTS_ENUMSPD) == USB_OTG_DSTS_ENUMSPD);
        Device()->DCTL |= USB_OTG_DCTL_CGINAK;
        USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_ENUMDNE;
    }

    if((Pending & USB_OTG_GINTSTS_RXFLVL) != 0)
    {
        USB_OTG_FS->GINTMSK &= ~USB_OTG_GINTMSK_RXFLVLM;

        while((USB_OTG_FS->GINTSTS & USB_OTG_GINTSTS_RXFLVL) != 0)
        {
            ReceivePacket();
        }

        USB_OTG_FS->GINTMSK |= USB_OTG_GINTMSK_RXFLVLM;
    }

    if((USB_OTG_FS->GINTSTS & USB_OTG_GINTSTS_OEPINT) != 0)
    {
        HandleOutInterrupt(EventSink);
    }

    if((USB_OTG_FS->GINTSTS & USB_OTG_GINTSTS_IEPINT) != 0)
    {
        HandleInInterrupt(EventSink);
    }

    if((Pending & USB_OTG_GINTSTS_USBSUSP) != 0)
    {
        USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_USBSUSP;
        EventSink.OnUsbSuspend();
    }

    if((Pending & USB_OTG_GINTSTS_WKUINT) != 0)
    {
        Device()->DCTL &= ~USB_OTG_DCTL_RWUSIG;
        USB_OTG_FS->GINTSTS = USB_OTG_GINTSTS_WKUINT;
        EventSink.OnUsbWakeup();
    }

    EventSink.OnUsbInterruptComplete();
}

#endif // F4 USB device
