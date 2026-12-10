#pragma once

#if defined(STM32F4xx)
#include "stm32f4xx.h"
#elif defined(STM32F7xx)
#include "stm32f7xx.h"
#elif defined(STM32H7xx)
#include "stm32h7xx.h"
#else
#error Select an implemented STM32 USB host family
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../Memory/inc/lib_c_memory_wrapper.h"

#define USBH_MAX_NUM_ENDPOINTS       2U
#define USBH_MAX_NUM_INTERFACES      2U
#define USBH_MAX_NUM_CONFIGURATION   1U
#define USBH_KEEP_CFG_DESCRIPTOR     1U
#define USBH_MAX_NUM_SUPPORTED_CLASS 1U
#define USBH_MAX_SIZE_CONFIGURATION  0x200U
#define USBH_MAX_DATA_BUFFER         0x200U
#define USBH_DEBUG_LEVEL             0U
#define USBH_USE_OS                  0U
#define USBH_IN_NAK_PROCESS          0U
#define USBH_malloc                 MemoryPool_Alloc
#define USBH_free                   MemoryPool_Free
#define USBH_memset                 memset
#define USBH_memcpy                 memcpy
#define USBH_UsrLog(...)             do { } while (0)
#define USBH_ErrLog(...)             do { } while (0)
#define USBH_DbgLog(...)             do { } while (0)

#ifndef UNUSED
#define UNUSED(Value) ((void)(Value))
#endif

#ifndef USB_HOST_IRQ_PRIO
#define USB_HOST_IRQ_PRIO 5U
#endif
