//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32F4_usb_backend.h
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

//-------------------------------------------------------------------------------------------------

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && defined(STM32F4xx)

//-------------------------------------------------------------------------------------------------
// Include(s)
//-------------------------------------------------------------------------------------------------

#include "../../device/port/STM32F4xx/stm32f4xx.h"
#include "../interface/lib_class_usb_device.h"

//-------------------------------------------------------------------------------------------------
// Define(s)
//-------------------------------------------------------------------------------------------------

#define USB_ENDPOINT_COUNT 			4

//-------------------------------------------------------------------------------------------------
// class definition(s)
//-------------------------------------------------------------------------------------------------

class STM32F4_USB_OTG_FS_Backend : public USB_DeviceBackend
{
    public:

                        STM32F4_USB_OTG_FS_Backend 	(void);
        
        USB_DeviceCapabilities_t GetCapabilities    (void) const override { return {USB_ENDPOINT_COUNT, false}; }
        void            ReadUniqueId             	(uint32_t* pWords) const override;
        bool            Initialize                	(void) override;
        void            Start                     	(void) override;
        void            HandleInterrupt           	(USB_DeviceEventSink& EventSink) override;
        void            ResetEndpoints            	(void) override;
        void            ResetNonControlEndpoints  	(void) override;
        void            CloseEndpoint            	(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void            FlushEndpoint            	(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void            SetAddress               	(uint8_t Address) override;
        bool            IsAddressed              	(void) const override;
        void            ConfigureEndpoint        	(uint8_t Endpoint, USB_DeviceDirection_e Direction,	USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize) override;
        void            SetEndpointState         	(uint8_t Endpoint, USB_DeviceDirection_e Direction, USB_DeviceEndpointState_e State) override;
        void            ClearEndpointHalt        	(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        bool            IsEndpointStalled        	(uint8_t Endpoint, USB_DeviceDirection_e Direction) const override;
        bool            IsEndpointTxReady        	(uint8_t Endpoint) const override;
        bool            IsEndpointTxStalled      	(uint8_t Endpoint) const override;
        bool            IsEndpointRxBlocked      	(uint8_t Endpoint) const override;
        void            EnableEndpointRx         	(uint8_t Endpoint, uint16_t Capacity) override;
        uint16_t        GetEndpointRxLength       	(uint8_t Endpoint) const override;
        void            ReadEndpointRx           	(uint8_t Endpoint, uint8_t* pData, uint16_t Length) override;
        void            Transmit                 	(uint8_t Endpoint, const uint8_t* pData, uint16_t Length) override;

    private:

        bool            WaitRegister             	(volatile uint32_t& Register, uint32_t Mask, bool Set) const;
        void            CheckResult              	(bool Success) const;
        void            DisableEndpoint          	(uint8_t Endpoint, USB_DeviceDirection_e Direction);
        void            ArmSetup                 	(void);
        void            ReceivePacket            	(void);
        void            HandleOutInterrupt       	(USB_DeviceEventSink& EventSink);
        void            HandleInInterrupt        	(USB_DeviceEventSink& EventSink);
        USB_OTG_DeviceTypeDef* Device            	(void) const;
        USB_OTG_INEndpointTypeDef* InEndpoint    	(uint8_t Endpoint) const;
        USB_OTG_OUTEndpointTypeDef* OutEndpoint  	(uint8_t Endpoint) const;
        volatile uint32_t* Fifo                  	(uint8_t Endpoint) const;

        bool            m_ReceiveArmed	[USB_ENDPOINT_COUNT];
        bool            m_TransmitBusy	[USB_ENDPOINT_COUNT];
        uint16_t        m_ReceiveLength	[USB_ENDPOINT_COUNT];
        uint16_t        m_MaxPacketSize	[2][USB_ENDPOINT_COUNT];
        uint8_t         m_ReceiveBuffer	[USB_ENDPOINT_COUNT][USB_CONTROL_PACKET_SIZE];
        uint8_t         m_Setup         [USB_SETUP_PACKET_SIZE];
};

#endif // (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && defined(STM32F4xx)
