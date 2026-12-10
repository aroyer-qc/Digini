//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb_host.h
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

#include "../lib_class_usbh_interface.h"

#if (USE_USB_DRIVER == DEF_ENABLED) && (USE_USB_HOST_DRIVER == DEF_ENABLED) && \
    (DIGINI_FATFS_USE_USB_KEY == DEF_ENABLED)

#include "usbh_core.h"
#include "usbh_msc.h"

class CUSB : public USB_HostInterface
{
    public:

                                CUSB                    (void);
                               ~CUSB                    (void) override;
                                CUSB                    (const CUSB&) = delete;
        CUSB&                   operator=               (const CUSB&) = delete;

        SystemState_e           Initialize              (void) override;
        SystemState_e           DeInitialize            (void) override;
        USB_MSC_HostStatus_e    GetStatus               (void) override;
        USB_MSC_HostStatus_e    Process                 (void) override;
        void                    IRQHandler              (void) override;
        void                    SetVBUSCallback         (USB_HostVBUSCallback_t Callback);
        SystemState_e           DriveVBUS               (bool Enable);
        USBH_HandleTypeDef*     GetUSBH_Handle           (void) { return &m_Host; }
        USB_MSC_HostStatus_e    m_MSC_HostStatus = USB_MSC_HOST_NO_INIT;

    private:
        static void             UserEvent               (USBH_HandleTypeDef* pHost, uint8_t Event);
        USBH_HandleTypeDef      m_Host;
        USB_HostVBUSCallback_t  m_VBUSCallback;
        bool                    m_Initialized;
};

extern CUSB USB;

#endif
