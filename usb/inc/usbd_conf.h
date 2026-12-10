#ifndef DIGINI_USBD_CONF_H
#define DIGINI_USBD_CONF_H

#if defined(STM32F4xx)
#include "stm32f4xx.h"
#elif defined(STM32L4xx)
#include "stm32l4xx.h"
#elif defined(STM32F7xx)
#include "stm32f7xx.h"
#elif defined(STM32H7xx)
#include "stm32h7xx.h"
#else
#error Select an implemented Digini USB device controller
#endif
#include <stdint.h>
#include <string.h>

#define USBD_MAX_NUM_INTERFACES          2U
#define USBD_MAX_NUM_CONFIGURATION       1U
#define USBD_MAX_STR_DESC_SIZ            128U
#define USBD_SELF_POWERED                0U
#define USBD_MAX_POWER                   0x32U
#define USBD_SUPPORT_USER_STRING_DESC    1U
#define USBD_CLASS_USER_STRING_DESC      0U
#define USBD_CLASS_BOS_ENABLED           0U
#define USBD_LPM_ENABLED                 0U

#ifdef __cplusplus
extern "C" {
#endif

void *USBD_static_malloc(uint32_t Size);
void USBD_static_free(void *pMemory);

#ifdef __cplusplus
}
#endif

#define USBD_malloc                     USBD_static_malloc
#define USBD_free                       USBD_static_free
#define USBD_memset                     memset
#define USBD_memcpy                     memcpy
#define USBD_UsrLog(...)                do { } while (0)
#define USBD_ErrLog(...)                do { } while (0)
#define USBD_DbgLog(...)                do { } while (0)
#ifndef UNUSED
#define UNUSED(Value)                   ((void)(Value))
#endif

#endif
