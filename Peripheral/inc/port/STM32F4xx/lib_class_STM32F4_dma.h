//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32F4_dma.h
//
//-------------------------------------------------------------------------------------------------
//
// Copyright(c) 2024 Alain Royer.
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

//-------------------------------------------------------------------------------------------------
// Define(s) and macro(s)
//-------------------------------------------------------------------------------------------------

#define DMA_MODE_NORMAL                0x00000000        // Normal Mode
#define DMA_MODE_CIRCULAR              DMA_SxCR_CIRC     // Circular Mode
#define DMA_MODE_PERIPHERAL_FLOW_CTRL  DMA_SxCR_PFCTRL   // Peripheral flow control mode

#define DMA_PERIPHERAL_NO_INCREMENT    0x00000000        // Peripheral increment mode Disable
#define DMA_PERIPHERAL_INCREMENT       DMA_SxCR_PINC     // Peripheral increment mode Enable

#define DMA_MEMORY_NO_INCREMENT        0x00000000        // Memory increment mode Disable
#define DMA_MEMORY_INCREMENT           DMA_SxCR_MINC     // Memory increment mode Enable

#define DMA_PERIPHERAL_SIZE_8_BITS     0x00000000        // Peripheral data alignment : uint8_t
#define DMA_PERIPHERAL_SIZE_16_BITS    DMA_SxCR_PSIZE_0  // Peripheral data alignment : uint16_t
#define DMA_PERIPHERAL_SIZE_32_BITS    DMA_SxCR_PSIZE_1  // Peripheral data alignment : uint32_t

#define DMA_MEMORY_SIZE_8_BITS         0x00000000        // Memory data alignment : uint8_t
#define DMA_MEMORY_SIZE_16_BITS        DMA_SxCR_MSIZE_0  // Memory data alignment : uint16_t
#define DMA_MEMORY_SIZE_32_BITS        DMA_SxCR_MSIZE_1  // Memory data alignment : uint32_t

#define DMA_PERIPHERAL_BURST_SINGLE    0x00000000                              // Peripheral burst single transfer configuration
#define DMA_PERIPHERAL_BURST_INC4      DMA_SxCR_PBURST_0                       // Peripheral burst of 4 beats transfer configuration
#define DMA_PERIPHERAL_BURST_INC8      DMA_SxCR_PBURST_1                       // Peripheral burst of 8 beats transfer configuration
#define DMA_PERIPHERAL_BURST_INC16     (DMA_SxCR_PBURST_0 | DMA_SxCR_PBURST_1) // Peripheral burst of 16 beats transfer configuration

#define DMA_MEMORY_BURST_SINGLE        0x00000000                              // Memory burst single transfer configuration
#define DMA_MEMORY_BURST_INC4          DMA_SxCR_MBURST_0                       // Memory burst of 4 beats transfer configuration
#define DMA_MEMORY_BURST_INC8          DMA_SxCR_MBURST_1                       // Memory burst of 8 beats transfer configuration
#define DMA_MEMORY_BURST_INC16         (DMA_SxCR_MBURST_0 | DMA_SxCR_MBURST_1) // Memory burst of 16 beats transfer configuration

#define DMA_CHANNEL_0                  0x00000000
#define DMA_CHANNEL_1                  DMA_SxCR_CHSEL_0
#define DMA_CHANNEL_2                  DMA_SxCR_CHSEL_1
#define DMA_CHANNEL_3                  (DMA_SxCR_CHSEL_0 | DMA_SxCR_CHSEL_1)
#define DMA_CHANNEL_4                  DMA_SxCR_CHSEL_2
#define DMA_CHANNEL_5                  (DMA_SxCR_CHSEL_2 | DMA_SxCR_CHSEL_0)
#define DMA_CHANNEL_6                  (DMA_SxCR_CHSEL_2 | DMA_SxCR_CHSEL_1)
#define DMA_CHANNEL_7                  (DMA_SxCR_CHSEL_2 | DMA_SxCR_CHSEL_1 | DMA_SxCR_CHSEL_0)
#define DMA_CHANNEL_8                  DMA_SxCR_CHSEL_3
#define DMA_CHANNEL_9                  (DMA_SxCR_CHSEL_3 | DMA_SxCR_CHSEL_0)

#define DMA_PRIORITY_LEVEL_LOW         0x00000000           // Priority level : Low
#define DMA_PRIORITY_LEVEL_MEDIUM      DMA_SxCR_PL_0        // Priority level : Medium
#define DMA_PRIORITY_LEVEL_HIGH        DMA_SxCR_PL_1        // Priority level : High
#define DMA_PRIORITY_LEVEL_VERY_HIGH   DMA_SxCR_PL          // Priority level : Very_High

#define DMA_PERIPHERAL_TO_MEMORY       0x00000000           // Peripheral to memory direction
#define DMA_MEMORY_TO_PERIPHERAL       DMA_SxCR_DIR_0       // Memory to peripheral direction
#define DMA_MEMORY_TO_MEMORY           DMA_SxCR_DIR_1       // Memory to memory direction

#define DMA_M2M_INCREMENT_SOURCE       DMA_SxCR_PINC
#define DMA_M2M_INCREMENT_DESTINATION  DMA_SxCR_MINC
#define DMA_M2M_INCREMENT_BOTH         (DMA_SxCR_MINC | DMA_SxCR_PINC)
#define DMA_M2M_INCREMENT_NONE         0
#define DMA_M2M_TRANSFERT_8_BITS       0
#define DMA_M2M_TRANSFERT_16_BITS      (DMA_SxCR_MSIZE_0 | DMA_SxCR_PSIZE_0)
#define DMA_M2M_TRANSFERT_32_BITS      (DMA_SxCR_MSIZE_1 | DMA_SxCR_PSIZE_1)

#define DMA_DISABLED                    (0xF0000000U)       // To disable DMA if not needed Reserved Bits in the register
#define DMA_MASK_FOR_DISABLED           ~(0xF0000000U)

#if (DIGINI_USE_DMA_MEM2MEM_FUNCTION == DEF_ENABLED)
    #define USE_DMA1                    1
    #define USE_DMA2                    2
    #define USE_STREAM0                 0
    #define USE_STREAM1                 1
    #define USE_STREAM2                 2
    #define USE_STREAM3                 3
    #define USE_STREAM4                 4
    #define USE_STREAM5                 5
    #define USE_STREAM6                 6
    #define USE_STREAM7                 7

    #if !defined(DMA_MEM2MEM_DMA_MODULE) || !defined(DMA_MEM2MEM_STREAM)
        #error DMA memory-to-memory module and stream must be configured
    #endif

    #if (DMA_MEM2MEM_DMA_MODULE == USE_DMA1)
        #define DMA_MEM2MEM_MODULE      DMA1
        #define DMA_MEM2MEM_ENABLE      RCC_AHB1ENR_DMA1EN
    #elif (DMA_MEM2MEM_DMA_MODULE == USE_DMA2)
        #define DMA_MEM2MEM_MODULE      DMA2
        #define DMA_MEM2MEM_ENABLE      RCC_AHB1ENR_DMA2EN
    #else
        #error Invalid DMA memory-to-memory module
    #endif

    #define DMA_MEM2MEM_SELECT_STREAM_IMPL(Module, Stream) DMA##Module##_Stream##Stream
    #define DMA_MEM2MEM_SELECT_STREAM(Module, Stream) DMA_MEM2MEM_SELECT_STREAM_IMPL(Module, Stream)
    #define DMA_MEM2MEM_STREAM_PTR DMA_MEM2MEM_SELECT_STREAM(DMA_MEM2MEM_DMA_MODULE, DMA_MEM2MEM_STREAM)

    #if (DMA_MEM2MEM_STREAM == USE_STREAM0)
        #define DMA_TCIF                DMA_LISR_TCIF0
        #define DMA_ERRIF               (DMA_LISR_TEIF0 | DMA_LISR_DMEIF0 | DMA_LISR_FEIF0)
        #define DMA_FLAG                (DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CFEIF0)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM1)
        #define DMA_TCIF                DMA_LISR_TCIF1
        #define DMA_ERRIF               (DMA_LISR_TEIF1 | DMA_LISR_DMEIF1 | DMA_LISR_FEIF1)
        #define DMA_FLAG                (DMA_LIFCR_CTCIF1 | DMA_LIFCR_CHTIF1 | DMA_LIFCR_CTEIF1 | DMA_LIFCR_CDMEIF1 | DMA_LIFCR_CFEIF1)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM2)
        #define DMA_TCIF                DMA_LISR_TCIF2
        #define DMA_ERRIF               (DMA_LISR_TEIF2 | DMA_LISR_DMEIF2 | DMA_LISR_FEIF2)
        #define DMA_FLAG                (DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 | DMA_LIFCR_CTEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM3)
        #define DMA_TCIF                DMA_LISR_TCIF3
        #define DMA_ERRIF               (DMA_LISR_TEIF3 | DMA_LISR_DMEIF3 | DMA_LISR_FEIF3)
        #define DMA_FLAG                (DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM4)
        #define DMA_TCIF                DMA_HISR_TCIF4
        #define DMA_ERRIF               (DMA_HISR_TEIF4 | DMA_HISR_DMEIF4 | DMA_HISR_FEIF4)
        #define DMA_FLAG                (DMA_HIFCR_CTCIF4 | DMA_HIFCR_CHTIF4 | DMA_HIFCR_CTEIF4 | DMA_HIFCR_CDMEIF4 | DMA_HIFCR_CFEIF4)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM5)
        #define DMA_TCIF                DMA_HISR_TCIF5
        #define DMA_ERRIF               (DMA_HISR_TEIF5 | DMA_HISR_DMEIF5 | DMA_HISR_FEIF5)
        #define DMA_FLAG                (DMA_HIFCR_CTCIF5 | DMA_HIFCR_CHTIF5 | DMA_HIFCR_CTEIF5 | DMA_HIFCR_CDMEIF5 | DMA_HIFCR_CFEIF5)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM6)
        #define DMA_TCIF                DMA_HISR_TCIF6
        #define DMA_ERRIF               (DMA_HISR_TEIF6 | DMA_HISR_DMEIF6 | DMA_HISR_FEIF6)
        #define DMA_FLAG                (DMA_HIFCR_CTCIF6 | DMA_HIFCR_CHTIF6 | DMA_HIFCR_CTEIF6 | DMA_HIFCR_CDMEIF6 | DMA_HIFCR_CFEIF6)
    #elif (DMA_MEM2MEM_STREAM == USE_STREAM7)
        #define DMA_TCIF                DMA_HISR_TCIF7
        #define DMA_ERRIF               (DMA_HISR_TEIF7 | DMA_HISR_DMEIF7 | DMA_HISR_FEIF7)
        #define DMA_FLAG                (DMA_HIFCR_CTCIF7 | DMA_HIFCR_CHTIF7 | DMA_HIFCR_CTEIF7 | DMA_HIFCR_CDMEIF7 | DMA_HIFCR_CFEIF7)
    #else
        #error Invalid DMA memory-to-memory stream
    #endif

    #if (DMA_MEM2MEM_STREAM < USE_STREAM4)
        #define DMA_ISR                 DMA_MEM2MEM_MODULE->LISR
        #define DMA_IFCR                DMA_MEM2MEM_MODULE->LIFCR
    #else
        #define DMA_ISR                 DMA_MEM2MEM_MODULE->HISR
        #define DMA_IFCR                DMA_MEM2MEM_MODULE->HIFCR
    #endif
#endif

//-------------------------------------------------------------------------------------------------
// Typedef(s)
//-------------------------------------------------------------------------------------------------

struct DMA_Info_t
{
    uint32_t            ConfigAndChannel;
    uint32_t            Flag;
    DMA_Stream_TypeDef* pDMA;
    IRQn_Type           IRQn_Channel;
    uint8_t             PreempPrio;
};

//-------------------------------------------------------------------------------------------------
// class(s)
//-------------------------------------------------------------------------------------------------

class DMA_Driver
{
    public:

        void        Initialize                              (DMA_Info_t* pInfo);
        void        SetTransfer                             (void* pSource, void* pDestination, size_t Length);
        void        SetSource                               (void* pSource);
        void        SetDestination                          (void* pDestination);

        void        ClearFlag                               (uint32_t Flag);
        bool        CheckFlag                               (uint32_t Flag);
        void        EnableIRQ                               (void);

        // Inline method
        void        Enable                                  (void)                              { SET_BIT(m_pDMA->CR, DMA_SxCR_EN);        }
        void        Disable                                 (void)                              { CLEAR_BIT(m_pDMA->CR, DMA_SxCR_EN);      }
        void        ClearFlag                               (void)                              { ClearFlag(m_Flag);                       }
        size_t      GetLength                               (void)                              { return size_t(m_pDMA->NDTR);             }
        void        SetLength                               (size_t Length)                     { m_pDMA->NDTR = uint32_t(Length);         }
        void        SetMemoryIncrement                      (void)                              { SET_BIT(m_pDMA->CR, DMA_SxCR_MINC);      }
        void        SetNoMemoryIncrement                    (void)                              { CLEAR_BIT(m_pDMA->CR, DMA_SxCR_MINC);    }
        void        SetFifoControl                          (uint32_t Control)                  { m_pDMA->FCR = Control;                   }
        void        RegisterCallback                        (CallbackInterface* pCallback)      { m_pCallback = pCallback;                 }
        void        EnableInterrupt                         (uint32_t Interrupt)                { SET_BIT(m_pDMA->CR, Interrupt);          }
        void        DisableInterrupt                        (uint32_t Interrupt)                { CLEAR_BIT(m_pDMA->CR, Interrupt);        }
        void        EnableTransmitCompleteInterrupt         (void)                              { SET_BIT(m_pDMA->CR, DMA_SxCR_TCIE);      }
        void        DisableTransmitCompleteInterrupt        (void)                              { CLEAR_BIT(m_pDMA->CR, DMA_SxCR_TCIE);    }
        void        EnableTransmitHalfCompleteInterrupt     (void)                              { SET_BIT(m_pDMA->CR, DMA_SxCR_HTIE);      }
        void        DisableTransmitHalfCompleteInterrupt    (void)                              { CLEAR_BIT(m_pDMA->CR, DMA_SxCR_HTIE);    }
        void        EnableDirectMode                        (void)                              { CLEAR_BIT(m_pDMA->FCR, DMA_SxFCR_DMDIS); }
        void        DisableDirectMode                       (void)                              { SET_BIT(m_pDMA->FCR, DMA_SxFCR_DMDIS);   }

    private:

        void        EnableClock                             (void);

        DMA_Stream_TypeDef*         m_pDMA;
        uint32_t                    m_Flag;
        IRQn_Type                   m_IRQn_Channel;
        uint8_t                     m_PreempPrio;
        uint32_t                    m_Direction;
        CallbackInterface*          m_pCallback;
};

//-------------------------------------------------------------------------------------------------
// Prototype(s)
//-------------------------------------------------------------------------------------------------

#if (DIGINI_USE_DMA_MEM2MEM_FUNCTION == DEF_ENABLED)
void DMA_MEM2MEM_Initialize     (void);
void DMA_Memcpy                 (void* pSource, void* pDestination, size_t Size, uint32_t Parameter = (DMA_M2M_INCREMENT_BOTH | DMA_M2M_TRANSFERT_8_BITS));
#endif

//-------------------------------------------------------------------------------------------------
// Global variable(s) and constant(s)
//-------------------------------------------------------------------------------------------------

#include "dma_var.h"         // Project variable

//-------------------------------------------------------------------------------------------------

