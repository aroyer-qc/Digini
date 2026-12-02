//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32F4_usb_backend.h
//
//-------------------------------------------------------------------------------------------------

#pragma once

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && defined(STM32F4xx)

#include "../../device/port/STM32F4xx/stm32f4xx.h"
#include "../interface/lib_class_usb_device.h"
#include "../../../../usb/inc/lib_class_usb_cdc.h"

//-------------------------------------------------------------------------------------------------
// Define(s)
//-------------------------------------------------------------------------------------------------

#define USB_F4_ENDPOINT_COUNT 4U

//-------------------------------------------------------------------------------------------------
// class definition(s)
//-------------------------------------------------------------------------------------------------

class STM32F4_USB_OTG_FS_Backend : public USB_DeviceBackend
{
    public:

                        STM32F4_USB_OTG_FS_Backend (void);
        void            ReadUniqueId              (uint32_t* pWords) const override;
        bool            Initialize                (void) override;
        void            Start                     (void) override;
        void            HandleInterrupt           (USB_DeviceEventSink& EventSink) override;
        void            ResetEndpoints            (void) override;
        void            ResetNonControlEndpoints  (void) override;
        void            CloseEndpoint            (uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void            FlushEndpoint            (uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void            SetAddress               (uint8_t Address) override;
        bool            IsAddressed              (void) const override;
        void            ConfigureEndpoint        (uint8_t Endpoint, USB_DeviceDirection_e Direction,
                                                   USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize) override;
        void            SetEndpointState         (uint8_t Endpoint, USB_DeviceDirection_e Direction,
                                                   USB_DeviceEndpointState_e State) override;
        void            ClearEndpointHalt        (uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        bool            IsEndpointStalled        (uint8_t Endpoint, USB_DeviceDirection_e Direction) const override;
        bool            IsEndpointTxReady        (uint8_t Endpoint) const override;
        bool            IsEndpointTxStalled      (uint8_t Endpoint) const override;
        bool            IsEndpointRxBlocked      (uint8_t Endpoint) const override;
        void            EnableEndpointRx         (uint8_t Endpoint, uint16_t Capacity) override;
        uint16_t        GetEndpointRxLength       (uint8_t Endpoint) const override;
        void            ReadEndpointRx           (uint8_t Endpoint, uint8_t* pData, uint16_t Length) override;
        void            Transmit                 (uint8_t Endpoint, const uint8_t* pData, uint16_t Length) override;

    private:

        bool            WaitRegister             (volatile uint32_t& Register, uint32_t Mask, bool Set) const;
        void            CheckResult              (bool Success) const;
        void            DisableEndpoint          (uint8_t Endpoint, USB_DeviceDirection_e Direction);
        void            ArmSetup                 (void);
        void            ReceivePacket            (void);
        void            HandleOutInterrupt       (USB_DeviceEventSink& EventSink);
        void            HandleInInterrupt        (USB_DeviceEventSink& EventSink);
        USB_OTG_DeviceTypeDef* Device            (void) const;
        USB_OTG_INEndpointTypeDef* InEndpoint    (uint8_t Endpoint) const;
        USB_OTG_OUTEndpointTypeDef* OutEndpoint  (uint8_t Endpoint) const;
        volatile uint32_t* Fifo                  (uint8_t Endpoint) const;

        bool            m_ReceiveArmed[USB_F4_ENDPOINT_COUNT];
        bool            m_TransmitBusy[USB_F4_ENDPOINT_COUNT];
        uint16_t        m_ReceiveLength[USB_F4_ENDPOINT_COUNT];
        uint16_t        m_MaxPacketSize[2][USB_F4_ENDPOINT_COUNT];
        uint8_t         m_ReceiveBuffer[USB_F4_ENDPOINT_COUNT][USB_CONTROL_PACKET_SIZE];
        uint8_t         m_Setup[8];
};

//-------------------------------------------------------------------------------------------------
// Global variable(s) and constant(s)
//-------------------------------------------------------------------------------------------------

#ifdef USB_DRIVER_GLOBAL
    STM32F4_USB_OTG_FS_Backend USB_DeviceBackendF4;
  #if (USE_USB_CDC_DRIVER == DEF_ENABLED)
    USB_CDC_ACM_Driver myUSB_CDC(USB_DeviceBackendF4);
  #endif
#else
    extern STM32F4_USB_OTG_FS_Backend USB_DeviceBackendF4;
  #if (USE_USB_CDC_DRIVER == DEF_ENABLED)
    extern USB_CDC_ACM_Driver myUSB_CDC;
  #endif
#endif

#endif // F4 USB device
