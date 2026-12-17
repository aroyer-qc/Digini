//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb_def.h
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

#pragma once

#include "../../../Digini/inc/lib_typedef.h"

#define USB_CONTROL_PACKET_SIZE 64U
#define USB_SETUP_PACKET_SIZE 8U
#define USB_ERROR_INVALID_CALLBACK 0x00000010U
#define USB_ENDPOINT_MASK 0x07U
#define USB_ENDPOINT_CONTROL 0U
#define USB_ENDPOINT_ISOCHRONOUS 1U
#define USB_ENDPOINT_BULK 2U
#define USB_ENDPOINT_INTERRUPT 3U
#define USB_SINGLE_BUFFER 0U
#define USB_DOUBLE_BUFFER 1U

enum USB_State_e
{
    USB_STATE_RESET   = 0x00,
    USB_STATE_READY   = 0x01,
    USB_STATE_ERROR   = 0x02,
    USB_STATE_BUSY    = 0x03,
    USB_STATE_TIMEOUT = 0x04
};

enum USB_LPM_State_e
{
    USB_LPM_L0 = 0x00,
    USB_LPM_L1 = 0x01,
    USB_LPM_L2 = 0x02,
    USB_LPM_L3 = 0x03,
};

enum USB_LPM_Message_e
{
    USB_LPM_L0_ACTIVE = 0x00,
    USB_LPM_L1_ACTIVE = 0x01,
};

enum USB_BCD_Message_e
{
    USB_BCD_ERROR                    = 0xFF,
    USB_BCD_CONTACT_DETECTION        = 0xFE,
    USB_BCD_STD_DOWNSTREAM_PORT      = 0xFD,
    USB_BCD_CHARGING_DOWNSTREAM_PORT = 0xFC,
    USB_BCD_DEDICATED_CHARGING_PORT  = 0xFB,
    USB_BCD_DISCOVERY_COMPLETED      = 0x00,
};

enum USB_Callback_e
{
    USB_CALLBACK_SOF        = 0x01,
    USB_CALLBACK_SETUP      = 0x02,
    USB_CALLBACK_RESET      = 0x03,
    USB_CALLBACK_SUSPEND    = 0x04,
    USB_CALLBACK_RESUME     = 0x05,
    USB_CALLBACK_CONNECT    = 0x06,
    USB_CALLBACK_DISCONNECT = 0x07,
    USB_CALLBACK_HARDWARE_INITIALIZE   = 0x08,
    USB_CALLBACK_HARDWARE_DEINITIALIZE = 0x09,
    USB_CALLBACK_DATA_OUT,
    USB_CALLBACK_DATA_IN,
    USB_CALLBACK_ISO_OUT_INCOMPLETE,
    USB_CALLBACK_ISO_IN_INCOMPLETE,
    USB_CALLBACK_LPM,
    USB_CALLBACK_BCD,
};

struct USB_Info_t
{
    uint8_t EndpointCount;
    bool    SOF_Enable;
    bool    LPM_Enable;
};

struct USB_Endpoint_t
{
    uint8_t  Number;
    uint8_t  IsIn;
    uint8_t  IsStall;
    uint8_t  Type;
    uint8_t  DataPID;
    uint16_t PMA_Address;
#if (DIGINI_USE_USB_DOUBLE_BUFFER == DEF_ENABLED)
    uint16_t PMA_Address0;
    uint16_t PMA_Address1;
    uint8_t  DoubleBuffer;
#endif
    uint32_t MaxPacketSize;
    uint8_t* pTransferBuffer;
    uint32_t TransferLength;
    uint32_t TransferCount;
#if (DIGINI_USE_USB_DOUBLE_BUFFER == DEF_ENABLED)
    uint32_t DoubleBufferLength;
    uint8_t  DoubleBufferFill;
#endif
};

class USB_Driver;

struct USB_CallbackInfo_t
{
    USB_Driver* pDriver;
    uint32_t    Value;
};

enum USB_DeviceDirection_e
{
    USB_DEVICE_DIRECTION_OUT,
    USB_DEVICE_DIRECTION_IN
};

enum USB_DeviceEndpointType_e
{
    USB_DEVICE_ENDPOINT_CONTROL     = USB_ENDPOINT_CONTROL,
    USB_DEVICE_ENDPOINT_ISOCHRONOUS = USB_ENDPOINT_ISOCHRONOUS,
    USB_DEVICE_ENDPOINT_BULK        = USB_ENDPOINT_BULK,
    USB_DEVICE_ENDPOINT_INTERRUPT   = USB_ENDPOINT_INTERRUPT
};

enum USB_DeviceEndpointState_e
{
    USB_DEVICE_ENDPOINT_DISABLED,
    USB_DEVICE_ENDPOINT_STALL,
    USB_DEVICE_ENDPOINT_NAK,
    USB_DEVICE_ENDPOINT_READY
};

struct USB_DeviceCapabilities_t
{
    uint8_t EndpointCount;
    bool    Isochronous;
};

enum USB_MSC_HostStatus_e
{
    USB_MSC_HOST_NO_INIT = 0,
    USB_MSC_DEV_DETACHED,
    USB_MSC_SPEED_ERROR,
    USB_MSC_DEV_NOT_SUPPORTED,
    USB_MSC_DEV_WRITE_PROTECT,
    USB_MSC_OVER_CURRENT,
    USB_MSC_DEV_CONNECTED,
    USB_MSC_HOST_ERROR
};

using USB_HostVBUSCallback_t = SystemState_e (*)(bool Enable);
