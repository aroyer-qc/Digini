//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb_class_base.h
//
//  Copyright (c) 2015 STMicroelectronics. All rights reserved.
//  C++ adaptation (c) 2026 Alain Royer.
//  Adapted from stm32-mw-usb-device v2.11.6 Core and class descriptor handling.
//  Licensed under SLA0044 Rev6; see ../LICENSE_ST_USB.md.
//  Use and execution restricted to STMicroelectronics processing units.
//
//-------------------------------------------------------------------------------------------------

#pragma once

//-------------------------------------------------------------------------------------------------
// Include file(s)
//-------------------------------------------------------------------------------------------------

#include "../../Peripheral/inc/port/interface/lib_class_usb_device.h"

//-------------------------------------------------------------------------------------------------

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && DIGINI_USB_DEVICE_CLASSES

//-------------------------------------------------------------------------------------------------
// Typedef(s)
//-------------------------------------------------------------------------------------------------

struct USB_DeviceIdentity_t
{
    uint16_t VendorId;
    uint16_t ProductId;
    const char* pManufacturer;
    const char* pProduct;
};

//-------------------------------------------------------------------------------------------------
// Class
//-------------------------------------------------------------------------------------------------

class USB_ClassBase : public USB_DeviceDriver
{
    public:

                            		USB_ClassBase           	(USB_DeviceBackend& Backend, const USB_DeviceIdentity_t& Identity);

    protected:

        bool                		InitializeClass         	(void) override;
        USBD_DescriptorsTypeDef* 	GetDescriptors     			(void) override;
        const uint8_t*      		GetClassConfiguration   	(uint16_t* pLength) const override;
        uint8_t*            		GetUserStringDescriptor 	(uint8_t Index, uint16_t* pLength) override;
        bool                		GetClassDescriptor      	(uint16_t Value, uint16_t Requested) override;
        uint8_t             		GetInterfaceCount       	(void) const override;
        void                		HandleClassControlOut   	(const uint8_t* pData, uint16_t Length) override;
        void                		CancelClassControl      	(void) override;
        bool                		ControlReceivePending   	(void) const override;
        void                		HandleEndpointHaltCleared	(uint8_t Endpoint) override;
        bool                		BeginControlReceive     	(uint8_t* pBuffer, uint16_t Length, uint16_t Capacity);
        bool                		SendString              	(const char* pText, uint16_t Requested);
        virtual void        		GetDeviceClass          	(uint8_t* pClass, uint8_t* pSubClass, uint8_t* pProtocol) const;
        virtual const uint8_t* 		GetConfiguration    		(uint16_t* pLength) const = 0;
        virtual const char* 		GetUserString           	(uint8_t Index) const;
        virtual void        		ControlReceiveComplete  	(uint16_t Length) = 0;

        USB_DeviceIdentity_t		 m_Identity;

    private:

        static uint8_t*     		GetDeviceDescriptor     	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetLanguageDescriptor   	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetManufacturerDescriptor	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetProductDescriptor    	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetSerialDescriptor     	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetConfigurationString  	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		GetInterfaceString      	(USBD_SpeedTypeDef Speed, uint16_t* pLength);
        static uint8_t*     		EncodeString            	(const char* pText, uint16_t* pLength);

        static USB_ClassBase* 		s_pActive;
        static uint8_t      		s_StringDescriptor		[USBD_MAX_STR_DESC_SIZ];
        static uint8_t      		s_DeviceDescriptor		[USB_LEN_DEV_DESC];

        uint8_t*            		m_pControlReceive;
        uint16_t            		m_ControlReceiveLength;
        uint16_t            		m_ControlReceiveCount;
};

#endif
