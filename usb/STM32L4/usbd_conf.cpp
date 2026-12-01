//-------------------------------------------------------------------------------------------------
//
//  File : usbd_conf.cpp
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

#if (USE_USB_DRIVER == DEF_ENABLED) && defined(STM32L4xx)

#include "usbd_core.h"

//-------------------------------------------------------------------------------------------------
// Private variable(s)
//-------------------------------------------------------------------------------------------------

static uint8_t s_USBDMemory[1024] __attribute__((aligned(8)));
static uint32_t s_USBDMemoryUsed = 0;

//-------------------------------------------------------------------------------------------------
// Function(s)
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

extern "C" USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef* pDevice)
{
    (void)pDevice;
    return USBD_OK;
}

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

extern "C" USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef* pDevice)
{
    (void)pDevice;
    return USBD_OK;
}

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

extern "C" uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef* pDevice, uint8_t EndpointAddress)
{
    USB_DeviceDriver* pDriver = USB_DeviceDriver::GetActiveDevice();
    (void)pDevice;
    return (pDriver == nullptr) ? 0U :
        pDriver->GetBackend().GetEndpointRxLength(EndpointAddress & 0x7FU);
}

extern "C" void USBD_LL_Delay(uint32_t Delay)
{
    LIB_Delay_mSec(Delay);
}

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

extern "C" void USBD_static_free(void* pMemory)
{
    (void)pMemory;
}

#endif // (USE_USB_DRIVER == DEF_ENABLED) && defined(STM32L4xx)
