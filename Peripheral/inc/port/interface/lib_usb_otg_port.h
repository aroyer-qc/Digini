#pragma once

#if defined(STM32F4xx)
#include "stm32f4xx.h"
#elif defined(STM32F7xx)
#include "stm32f7xx.h"
#elif defined(STM32H7xx)
#include "stm32h7xx.h"
#else
#error Select an implemented STM32 OTG family
#endif

#if (USE_USB_OTG_HS_CODE == DEF_ENABLED)
  #if !defined(USB_OTG_HS)
    #error This MCU has no OTG HS controller
  #endif
  #define DIGINI_USB_OTG USB_OTG_HS
  #define DIGINI_USB_OTG_IRQ OTG_HS_IRQn
  #define DIGINI_USB_OTG_ENDPOINT_COUNT 8U
#else
  #if !defined(USB_OTG_FS)
    #error This MCU has no OTG FS controller; select its OTG HS controller with the embedded FS PHY
  #endif
  #define DIGINI_USB_OTG USB_OTG_FS
  #define DIGINI_USB_OTG_IRQ OTG_FS_IRQn
  #if defined(STM32F4xx)
    #define DIGINI_USB_OTG_ENDPOINT_COUNT 4U
  #elif defined(STM32F7xx)
    #define DIGINI_USB_OTG_ENDPOINT_COUNT 6U
  #else
    #define DIGINI_USB_OTG_ENDPOINT_COUNT 8U
  #endif
#endif
