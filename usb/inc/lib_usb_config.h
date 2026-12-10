//-------------------------------------------------------------------------------------------------
//
//  File : lib_usb_config.h
//
//-------------------------------------------------------------------------------------------------

#pragma once

#ifndef USE_USB_HOST_DRIVER
#define USE_USB_HOST_DRIVER DEF_DISABLED
#endif

#ifndef USE_USB_DEVICE_DRIVER
#define USE_USB_DEVICE_DRIVER (USE_USB_HOST_DRIVER != DEF_ENABLED)
#endif

#if (USE_USB_HOST_DRIVER == DEF_ENABLED) && (USE_USB_DEVICE_DRIVER == DEF_ENABLED)
#error Select either USB host or USB device for the controller, not both
#endif

#if (USE_USB_HOST_DRIVER != DEF_ENABLED) && (USE_USB_DEVICE_DRIVER != DEF_ENABLED)
#error Select a USB controller role
#endif

#if (USE_USB_DEVICE_DRIVER == DEF_ENABLED)
#include "usb_cfg.h"
#if defined(STM32F4xx) || defined(STM32F7xx) || defined(STM32H7xx)
  #if ((USE_USB_OTG_HS_CODE == DEF_ENABLED) == (USE_USB_OTG_FS_CODE == DEF_ENABLED))
    #error Select exactly one OTG controller with its embedded Full Speed PHY
  #endif
  #if defined(STM32F4xx) && (USE_USB_OTG_HS_CODE == DEF_ENABLED)
    #error The F4 device backend requires the OTG FS controller with its internal PHY
  #endif
  #if (DIGINI_USE_USB_LPM == DEF_ENABLED) || (DIGINI_USE_USB_BCD == DEF_ENABLED) || \
      (DIGINI_USE_USB_DOUBLE_BUFFER == DEF_ENABLED) || (DIGINI_USE_USB_ISOCHRONOUS == DEF_ENABLED)
    #error The OTG device backend does not implement LPM, BCD, PMA double buffering, or isochronous endpoints
  #endif
#elif !defined(STM32L4xx)
  #error No Digini USB device controller is implemented for this family
#endif
#if (USE_USB_AUDIO_DRIVER == DEF_ENABLED)
#error USB Audio device class is not implemented
#endif
#if (USE_USB_CDC_DRIVER != DEF_ENABLED) && (USE_USB_HID_DRIVER != DEF_ENABLED) && \
    (USE_USB_CUSTOM_HID_DRIVER != DEF_ENABLED) && (USE_USB_MSC_DRIVER != DEF_ENABLED) && \
    (USE_USB_DFU_DRIVER != DEF_ENABLED) && (USE_USB_DFU_RUNTIME_DRIVER != DEF_ENABLED)
#error Enable at least one USB device class
#endif
#endif

#if (USE_USB_HOST_DRIVER == DEF_ENABLED)
  #if defined(STM32L4xx)
    #error The STM32L4 USB FS/PMA controller does not support USB host mode
  #elif !defined(STM32F4xx) && !defined(STM32F7xx) && !defined(STM32H7xx)
    #error No Digini USB host controller is implemented for this family
  #endif
  #if (DIGINI_FATFS_USE_USB_KEY != DEF_ENABLED)
    #error The Digini USB host driver requires the MSC USB key configuration
  #endif
  #if ((USE_USB_OTG_HS_CODE == DEF_ENABLED) == (USE_USB_OTG_FS_CODE == DEF_ENABLED))
    #error Select exactly one OTG controller with its embedded Full Speed PHY
  #endif
#endif
