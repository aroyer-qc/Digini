//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb.h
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

#if (USE_USB_DRIVER == DEF_ENABLED)

#include "../../../usb/inc/lib_usb_config.h"
#include "lib_class_usb_def.h"

#if (USE_USB_DEVICE_DRIVER == DEF_ENABLED)

  #if defined(STM32F4xx)
    #include "STM32F4xx/lib_class_STM32F4_usb_backend.h"
    using USB_DeviceBackendDriver = STM32F4_USB_OTG_FS_Backend;
  #elif defined(STM32L4xx)
    #include "STM32L4xx/lib_class_STM32L4_usb_backend.h"
    using USB_DeviceBackendDriver = STM32L4_USB_PMA_Backend;
  #elif defined(STM32F7xx) || defined(STM32H7xx)
    #include "interface/lib_class_usb_otg_backend.h"
    using USB_DeviceBackendDriver = STM32_USB_OTG_Backend;
  #else
    #error No Digini USB device controller is implemented for this family
  #endif

  extern USB_DeviceBackendDriver USB_Backend;
  #if (USE_USB_CDC_DRIVER == DEF_ENABLED)
    #include "../../../usb/inc/lib_class_usb_cdc.h"
    extern USB_CDC_ACM_Driver myUSB_CDC;
  #endif

#elif (USE_USB_HOST_DRIVER == DEF_ENABLED)

  #if defined(STM32L4xx)
    #error The STM32L4 USB FS/PMA controller does not support USB host mode
  #else
    #include "interface/lib_class_usb_host.h"
  #endif

#endif

#endif // (USE_USB_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------
