#pragma once

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED) && \
    (defined(STM32F7xx) || defined(STM32H7xx))

#include "lib_usb_otg_port.h"
#include "lib_usb_device_backend.h"
#if defined(STM32F7xx)
#include "stm32f7xx_hal_pcd.h"
#else
#include "stm32h7xx_hal_pcd.h"
#endif

class STM32_USB_OTG_Backend : public USB_DeviceBackend
{
    public:
        STM32_USB_OTG_Backend(void);
        USB_DeviceCapabilities_t GetCapabilities(void) const override;
        void ReadUniqueId(uint32_t* pWords) const override;
        bool Initialize(void) override;
        void Start(void) override;
        void HandleInterrupt(USB_DeviceEventSink& EventSink) override;
        void ResetEndpoints(void) override;
        void ResetNonControlEndpoints(void) override;
        void CloseEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void FlushEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        void SetAddress(uint8_t Address) override;
        bool IsAddressed(void) const override;
        void ConfigureEndpoint(uint8_t Endpoint, USB_DeviceDirection_e Direction,
                               USB_DeviceEndpointType_e Type, uint16_t MaxPacketSize) override;
        void SetEndpointState(uint8_t Endpoint, USB_DeviceDirection_e Direction,
                              USB_DeviceEndpointState_e State) override;
        void ClearEndpointHalt(uint8_t Endpoint, USB_DeviceDirection_e Direction) override;
        bool IsEndpointStalled(uint8_t Endpoint, USB_DeviceDirection_e Direction) const override;
        bool IsEndpointTxReady(uint8_t Endpoint) const override;
        bool IsEndpointTxStalled(uint8_t Endpoint) const override;
        bool IsEndpointRxBlocked(uint8_t Endpoint) const override;
        void EnableEndpointRx(uint8_t Endpoint, uint16_t Capacity) override;
        uint16_t GetEndpointRxLength(uint8_t Endpoint) const override;
        void ReadEndpointRx(uint8_t Endpoint, uint8_t* pData, uint16_t Length) override;
        void Transmit(uint8_t Endpoint, const uint8_t* pData, uint16_t Length) override;
        void Notify(USB_Callback_e Event, uint8_t Endpoint = 0);

    private:
        void CheckResult(bool Success) const;
        uint8_t GetAddress(uint8_t Endpoint, USB_DeviceDirection_e Direction) const;
        volatile uint32_t& EndpointControl(uint8_t Endpoint, USB_DeviceDirection_e Direction) const;

        PCD_HandleTypeDef m_Controller;
        USB_DeviceEventSink* m_pEventSink;
        bool m_ReceiveArmed[DIGINI_USB_OTG_ENDPOINT_COUNT];
        bool m_TransmitBusy[DIGINI_USB_OTG_ENDPOINT_COUNT];
        uint16_t m_MaxPacketSize[2][DIGINI_USB_OTG_ENDPOINT_COUNT];
        uint16_t m_ReceiveLength[DIGINI_USB_OTG_ENDPOINT_COUNT];
        uint8_t m_ReceiveBuffer[DIGINI_USB_OTG_ENDPOINT_COUNT][USB_CONTROL_PACKET_SIZE];
        uint8_t m_TransmitBuffer[DIGINI_USB_OTG_ENDPOINT_COUNT][USB_CONTROL_PACKET_SIZE];
        uint8_t m_Address;
};

#endif
