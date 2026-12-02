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
#if (USE_USB_AUDIO_DRIVER == DEF_ENABLED)
#error USB Audio device class is not implemented
#endif
#if (USE_USB_CDC_DRIVER != DEF_ENABLED) && (USE_USB_HID_DRIVER != DEF_ENABLED) && \
    (USE_USB_CUSTOM_HID_DRIVER != DEF_ENABLED) && (USE_USB_MSC_DRIVER != DEF_ENABLED) && \
    (USE_USB_DFU_DRIVER != DEF_ENABLED) && (USE_USB_DFU_RUNTIME_DRIVER != DEF_ENABLED)
#error Enable at least one USB device class
#endif
#endif
