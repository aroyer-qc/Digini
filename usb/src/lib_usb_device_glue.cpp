//-------------------------------------------------------------------------------------------------
//
//  File : lib_usb_device_glue.cpp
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

#include "lib_digini.h"

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED)

#include "usbd_core.h"

//-------------------------------------------------------------------------------------------------
// Private variable(s)
//-------------------------------------------------------------------------------------------------

static uint8_t s_USBDMemory[1024] __attribute__((aligned(8)));
static uint32_t s_USBDMemoryUsed = 0;

//-------------------------------------------------------------------------------------------------
// Function(s)
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_Init
// Parameter(s):   pDevice - ST device handle
// Return:         USB initialization status
// Description:    Initialize the selected backend and its control endpoint.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef* pDevice)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if((pDriver == nullptr) || !pDriver->GetBackend().Initialize())
    {
        return USBD_FAIL;
    }

    pDriver->GetBackend().ResetEndpoints();
    pDevice->dev_speed = USBD_SPEED_FULL;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_DeInit
// Parameter(s):   pDevice - ST device handle
// Return:         USBD_OK
// Description:    Retain the application-owned backend for the firmware lifetime.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef* pDevice)
{
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_Start
// Parameter(s):   pDevice - ST device handle
// Return:         USB start status
// Description:    Connect the active backend to the host.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef* pDevice)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }
    pDriver->GetBackend().Start();
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_Stop
// Parameter(s):   pDevice - ST device handle
// Return:         USBD_OK
// Description:    Preserve the existing lifetime-managed backend stop behavior.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef* pDevice)
{
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_OpenEP
// Parameter(s):   pDevice, EndpointAddress, Type, MaxPacketSize - endpoint configuration
// Return:         USB endpoint status
// Description:    Translate ST endpoint configuration to the shared backend contract.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress,
                                               uint8_t Type, uint16_t MaxPacketSize)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    uint8_t Endpoint = EndpointAddress & 0x7FU;
    USB_DeviceDirection_e Direction = (EndpointAddress & 0x80U) ?
        USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT;
    USB_DeviceCapabilities_t Capabilities = pDriver->GetBackend().GetCapabilities();
    if((Endpoint >= Capabilities.EndpointCount) || (Type > USB_ENDPOINT_INTERRUPT) ||
       ((Type == USB_ENDPOINT_ISOCHRONOUS) && !Capabilities.Isochronous) ||
       (MaxPacketSize == 0U) || (MaxPacketSize > USB_CONTROL_PACKET_SIZE))
    {
        return USBD_FAIL;
    }
    USBD_EndpointTypeDef* pEndpoint = (Direction == USB_DEVICE_DIRECTION_IN) ?
        &pDevice->ep_in[Endpoint] : &pDevice->ep_out[Endpoint];
    pEndpoint->maxpacket = MaxPacketSize;
    pEndpoint->is_used = 1U;
    pEndpoint->status = 0U;

    if(Endpoint == 0U)
    {
        return USBD_OK;
    }

    USB_DeviceEndpointType_e DiginiType;
    switch(Type)
    {
        case USBD_EP_TYPE_ISOC: DiginiType = USB_DEVICE_ENDPOINT_ISOCHRONOUS; break;
        case USBD_EP_TYPE_BULK: DiginiType = USB_DEVICE_ENDPOINT_BULK; break;
        case USBD_EP_TYPE_INTR: DiginiType = USB_DEVICE_ENDPOINT_INTERRUPT; break;
        default: DiginiType = USB_DEVICE_ENDPOINT_CONTROL; break;
    }

    pDriver->GetBackend().ConfigureEndpoint(Endpoint, Direction, DiginiType, MaxPacketSize);
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_CloseEP
// Parameter(s):   pDevice, EndpointAddress - endpoint to close
// Return:         USB endpoint status
// Description:    Release a data endpoint and clear its ST bookkeeping.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }

    uint8_t Endpoint = EndpointAddress & 0x7FU;
    USB_DeviceDirection_e Direction = (EndpointAddress & 0x80U) ?
        USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT;
    if(Endpoint != 0U)
    {
        pDriver->GetBackend().CloseEndpoint(Endpoint, Direction);
    }
    if(Direction == USB_DEVICE_DIRECTION_IN)
    {
        pDevice->ep_in[Endpoint].is_used = 0U;
    }
    else
    {
        pDevice->ep_out[Endpoint].is_used = 0U;
    }
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_FlushEP
// Parameter(s):   pDevice, EndpointAddress - endpoint to flush
// Return:         USB endpoint status
// Description:    Discard a backend endpoint's queued transfer data.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_FlushEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }
    pDriver->GetBackend().FlushEndpoint(EndpointAddress & 0x7FU,
        (EndpointAddress & 0x80U) ? USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT);
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_StallEP
// Parameter(s):   pDevice, EndpointAddress - endpoint to halt
// Return:         USB endpoint status
// Description:    Request a STALL handshake from the active backend.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }
    pDriver->GetBackend().SetEndpointState(EndpointAddress & 0x7FU,
        (EndpointAddress & 0x80U) ? USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT,
        USB_DEVICE_ENDPOINT_STALL);
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_ClearStallEP
// Parameter(s):   pDevice, EndpointAddress - endpoint to resume
// Return:         USB endpoint status
// Description:    Reset the backend data toggle and notify the class of halt recovery.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }
    uint8_t Endpoint = EndpointAddress & 0x7FU;
    USB_DeviceDirection_e Direction = (EndpointAddress & 0x80U) ?
        USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT;
    pDriver->GetBackend().ClearEndpointHalt(Endpoint, Direction);
    pDriver->EndpointHaltCleared(Endpoint);
    (void)pDevice;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_IsStallEP
// Parameter(s):   pDevice, EndpointAddress - endpoint to inspect
// Return:         One when halted, zero otherwise
// Description:    Expose the backend STALL state to standard control requests.
//
//-------------------------------------------------------------------------------------------------
extern "C" uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    (void)pDevice;
    if(pDriver == nullptr)
    {
        return 0U;
    }
    return pDriver->GetBackend().IsEndpointStalled(EndpointAddress & 0x7FU,
        (EndpointAddress & 0x80U) ? USB_DEVICE_DIRECTION_IN : USB_DEVICE_DIRECTION_OUT) ? 1U : 0U;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_SetUSBAddress
// Parameter(s):   pDevice, Address - device handle and assigned address
// Return:         USB address status
// Description:    Keep the backend address and ST device handle synchronized.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef* pDevice, uint8_t Address)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if(pDriver == nullptr)
    {
        return USBD_FAIL;
    }
    pDriver->GetBackend().SetAddress(Address);
    pDevice->dev_address = Address;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_Transmit
// Parameter(s):   pDevice, EndpointAddress, pBuffer, Length - IN transfer
// Return:         USB transfer status
// Description:    Forward one bounded packet while the ST core segments control transfers.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress,
                                                 uint8_t* pBuffer, uint32_t Length)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    uint8_t Endpoint = EndpointAddress & 0x7FU;
    if((pDriver == nullptr) || ((Endpoint != 0U) && (Length > USB_CONTROL_PACKET_SIZE)))
    {
        return USBD_FAIL;
    }
    if(Endpoint != 0U)
    {
        pDevice->ep_in[Endpoint].pbuffer = pBuffer;
        pDevice->ep_in[Endpoint].total_length = Length;
    }
    else if(Length > USB_CONTROL_PACKET_SIZE)
    {
        Length = USB_CONTROL_PACKET_SIZE;
    }
    pDriver->GetBackend().Transmit(Endpoint, pBuffer, static_cast<uint16_t>(Length));
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_PrepareReceive
// Parameter(s):   pDevice, EndpointAddress, pBuffer, Length - OUT transfer
// Return:         USB transfer status
// Description:    Arm a packet in backend-owned storage rather than retaining the caller buffer.
//
//-------------------------------------------------------------------------------------------------
extern "C" USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef* pDevice,
                                                       uint8_t EndpointAddress, uint8_t* pBuffer,
                                                       uint32_t Length)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    if((pDriver == nullptr) || (Length > UINT16_MAX))
    {
        return USBD_FAIL;
    }
    uint8_t Endpoint = EndpointAddress & 0x7FU;
    uint16_t Capacity = static_cast<uint16_t>(Length);
    if(Capacity > USB_CONTROL_PACKET_SIZE)
    {
        Capacity = USB_CONTROL_PACKET_SIZE;
    }
    pDriver->GetBackend().EnableEndpointRx(Endpoint, Capacity);
    (void)pDevice;
    (void)pBuffer;
    return USBD_OK;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_GetRxDataSize
// Parameter(s):   pDevice, EndpointAddress - completed OUT endpoint
// Return:         Received packet byte count
// Description:    Report the packet size retained by the active backend.
//
//-------------------------------------------------------------------------------------------------
extern "C" uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    (void)pDevice;
    return (pDriver == nullptr) ? 0U :
        pDriver->GetBackend().GetEndpointRxLength(EndpointAddress & 0x7FU);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_LL_Delay
// Parameter(s):   Delay - milliseconds
// Return:         void
// Description:    Route middleware delays through the Digini delay helper.
//
//-------------------------------------------------------------------------------------------------
extern "C" void USBD_LL_Delay(uint32_t Delay)
{
    LIB_Delay_mSec(Delay);
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_static_malloc
// Parameter(s):   Size - requested allocation size
// Return:         Aligned storage, or nullptr when exhausted
// Description:    Allocate middleware state from the bounded lifetime arena.
//
//-------------------------------------------------------------------------------------------------
extern "C" void* USBD_static_malloc(uint32_t Size)
{
    uint32_t Offset = (s_USBDMemoryUsed + 7U) & ~7U;
    if((Size == 0U) || (Offset > sizeof(s_USBDMemory)) ||
       (Size > sizeof(s_USBDMemory) - Offset))
    {
        return nullptr;
    }

    void* pMemory = &s_USBDMemory[Offset];
    s_USBDMemoryUsed = Offset + Size;
    memset(pMemory, 0, Size);
    return pMemory;
}

//-------------------------------------------------------------------------------------------------
//
// Function:       USBD_static_free
// Parameter(s):   pMemory - lifetime arena allocation
// Return:         void
// Description:    Retain middleware storage until firmware reset.
//
//-------------------------------------------------------------------------------------------------
extern "C" void USBD_static_free(void* pMemory)
{
    (void)pMemory;
}

#endif // USB device
