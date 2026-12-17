//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32L4_tim.cpp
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

//-------------------------------------------------------------------------------------------------
// Include file(s)
//-------------------------------------------------------------------------------------------------

#define TIM_DRIVER_GLOBAL
#include "./lib_digini.h"
#undef  TIM_DRIVER_GLOBAL

//-------------------------------------------------------------------------------------------------

#if (USE_TIM_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------
// Define(s)
//-------------------------------------------------------------------------------------------------

#define TIM_BACK_OFFSET_RESET_REGISTER             0x20
#define TIM_16_BITS_MASK                           0xFFFF

//-------------------------------------------------------------------------------------------------
//
//   Class: TIM_Driver
//
//
//   Description:   Class to handle basic TIM functionality
//
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
//
//   Constructor:   TIM_Driver
//
//   Parameter(s):  TimID                  ID for the data to use for this class
//
//   Description:   Initializes the TIM_Driver class
//
//-------------------------------------------------------------------------------------------------
TIM_Driver::TIM_Driver(TIM_ID_e TimID)
{
    m_pInfo = (TIM_Info_t*)&TIM_Info[TimID];
    m_pTim  = m_pInfo->pTIMx;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           Initialize
//
//  Parameter(s):   None
//  Return:         None
//
//  Description:    Configure the module
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::Initialize(void)
{
    // Reset and Enable clock module
    *(uint32_t*)((uint32_t)m_pInfo->RCC_APBxEN_Register - TIM_BACK_OFFSET_RESET_REGISTER) |=  m_pInfo->RCC_APBxPeriph;
    *(uint32_t*)((uint32_t)m_pInfo->RCC_APBxEN_Register - TIM_BACK_OFFSET_RESET_REGISTER) &= ~m_pInfo->RCC_APBxPeriph;
    *(m_pInfo->RCC_APBxEN_Register) |= m_pInfo->RCC_APBxPeriph;

    // Set the prescaler value
    m_pTim->PSC = m_pInfo->Prescaler - 1;

    // Set the auto reload register
  #if (TIM_DRIVER_SUPPORT_16_BITS_TIM_CFG == DEF_ENABLED)
    if((m_pTim != TIM2))
//        && (m_pTim != TIM5))          412 has no timer 5... need to discriminate this using L4 version
    {
        MODIFY_REG(m_pInfo->Reload, TIM_16_BITS_MASK, m_pInfo->Reload); // Keep only low 16 bits
    }
  #endif

  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(m_pTim == LPTIM1)
    {
        ((LPTIM_TypeDef*)m_pTim)->ARR = m_pInfo->Reload;
    }
    else
  #endif
    {
        m_pTim->ARR = m_pInfo->Reload;
        m_pTim->CNT = m_pInfo->Reload - 1;      // Prevent PWM from been active on activation
    }

    // Set mode and Auto-reload preload enable
  #if (TIM_DRIVER_SUPPORT_BASIC_TIM_CFG == DEF_ENABLED)
    if((m_pTim == TIM6) || (m_pTim == TIM7))
    {
        Mode = 0;
    }
  #endif

  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(m_pTim == LPTIM1)
    {
        if m_pInfo->Mode == TMR_OPMODE_REPETITIVE)
        {
            m_LPTIM1_ContinuousMode = true;
        }
        else
        {
            m_LPTIM1_ContinuousMode = false;
        }

        SET_BIT(LPTIM1->CFGR, LPTIM_CFGR_PRELOAD);
    }
    else
  #endif
    {
        ((TIM_TypeDef*)m_pTim)->CR1 = m_pInfo->Mode | TIM_CR1_ARPE;
    }

    // Set the update interrupt enable
    if((m_pInfo->IRQ_DMA_SourceEnable & (TIM_IRQ_UPDATE | TIM_DMA_UPDATE)) != 0)
    {
      #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
        if(m_pTim == LPTIM1)
        {
            SET_BIT(LPTIM1->ICR, LPTIM_ICR_ARRMCF);
            SET_BIT(LPTIM1->IER, LPTIM_IER_ARRMIE);
        }
        else
      #endif
        {
             CLEAR_BIT(((TIM_TypeDef*)m_pTim)->SR, TIM_SR_UIF);
            ((TIM_TypeDef*)m_pTim)->DIER = TIM_DIER_UIE;
        }
    }

    ((TIM_TypeDef*)m_pTim)->DIER |= m_pInfo->IRQ_DMA_SourceEnable;  // Enable all source according to configuration

    // Configure interrupt priority for TIM
    if(m_pInfo->IRQn_Channel != ISR_NONE_IRQn)
    {
        ISR_Init(m_pInfo->IRQn_Channel, m_pInfo->PreempPrio);    // Configure interrupt priority for TIM
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           RegisterCallBack
//
//  Parameter(s):   pCallBack       Callback for application.
//  Return:         None
//
//  Description:    Set callback for application.
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::RegisterCallBack(TIM_CallBack_t pCallBack)
{
    m_pCallBack = pCallBack;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           TimeBaseToPrescaler
//
//  Parameter(s):   TimeBase        Timebase precision required in 1 uSec.
//  Return:         int32_t         Prescaler value
//
//  Description:    Calculate prescaler for the specified time base
//
//-------------------------------------------------------------------------------------------------
/*
uint32_t TIM_Driver::TimeBaseToPrescaler(uint32_t TimeBase)
{
    VAR_UNUSED(TimeBase);
    // if requested
    // TODO (Alain#2#) a function to calculate right value for a requested time period
    return 0;
}
*/
//-------------------------------------------------------------------------------------------------
//
//  Name:           Start
//
//  Parameter(s):   None
//  Return:         void
//
//  Description:    Start the timer
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::Start(void)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        SET_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                   // Start the timer LPTIM1

        if(m_LPTIM1_ContinuousMode == true)
        {
            SET_BIT(LPTIM1->CR, LPTIM_CR_CNTSTRT);
        }
        else
        {
            SET_BIT(LPTIM1->CR, LPTIM_CR_SNGSTRT);
        }
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM14_CFG == DEF_ENABLED)
        SET_BIT(m_pTim->CR1, TIM_CR1_CEN);                    // Start any other timer
      #endif
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           ReStart
//
//  Parameter(s):   None
//  Return:         void
//
//  Description:    Restart the timer from beginning
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::ReStart(void)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        CLEAR_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                         // Stop the timer LPTIM1
        LPTIM1->CNT = 0;
        SET_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                           // Start the timer LPTIM1
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        CLEAR_BIT(m_pTim->CR1, TIM_CR1_CEN);                          // Stop the timer
        m_pTim->CNT = 0;                                              // Reset counter
        SET_BIT(m_pTim->CR1, TIM_CR1_CEN);                            // Start the timer
      #endif
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           Stop
//
//  Parameter(s):   None
//  Return:         void
//
//  Description:    Stop the timer
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::Stop(void)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        CLEAR_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                         // Stop the timer LPTIM1
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        CLEAR_BIT(m_pTim->CR1, TIM_CR1_CEN);                            // Stop any other timer
      #endif
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           SetReload
//
//  Parameter(s):   Value           New reload value
//  Return:         void
//
//  Description:    Reload a new period for timer and restart it
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::SetReload(uint32_t Value)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        CLEAR_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                         // Stop the timer LPTIM1
        LPTIM1->ARR = Value;                                            // Reload a new value
        LPTIM1->CNT = 0;                                                // Reset counter
        SET_BIT(LPTIM1->CR, LPTIM_CR_ENABLE);                           // Start the timer LPTIM1
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        CLEAR_BIT(m_pTim->CR1, TIM_CR1_CEN);                            // Stop the timer
        m_pTim->ARR = Value;                                            // Reload a new value
        m_pTim->CNT = 0;                                                // Reset counter
        SET_BIT(m_pTim->CR1, TIM_CR1_CEN);                              // Start the timer
      #endif
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           GetReload
//
//  Parameter(s):   Value           New reload value
//  Return:         void
//
//  Description:    Reload a new period for timer and restart it
//
//-------------------------------------------------------------------------------------------------
uint32_t TIM_Driver::GetReload(void)
{
    uint32_t Reload = 0;

  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        Reload = LPTIM1->ARR;                                                 // Get Reload value
    }
    else
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        Reload = m_pTim->ARR;                                                 // Get Reload value
      #endif
    }
  #endif

    return Reload;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           GetCounterValue
//
//  Parameter(s):   None
//  Return:         Value
//
//  Description:    Get the actual counter value
//
//-------------------------------------------------------------------------------------------------
uint32_t TIM_Driver::GetCounterValue(void)
{
    uint32_t Counter = 0;

  #if (TIM_DRIVER_SUPPORT_LPTIM1_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        Counter = LPTIM1->CNT;
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        Counter = m_pTim->CNT;
      #endif
    }

    return Counter;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           ClearConfigCompareChannel
//
//  Parameter(s):   Channel             ID of channel
//  Return:         None
//
//  Description:    Clear the configuration register for the specific channel
//
//-------------------------------------------------------------------------------------------------
#if (TIM_DRIVER_SUPPORT_COMPARE_CFG == DEF_ENABLED)
void TIM_Driver::ClearConfigCompareChannel(TIM_Compare_e Channel)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_COMPARE_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        switch(Channel)
        {
            case TIM_CHANNEL_1: { LPTIM1->CCER  &= ~TIM_CCER_OC1_MASK;
                                  LPTIM1->CCMR1 &= ~TIM_CCMR1_OC1_MASK; } break;  // Clear config for OC1
            case TIM_CHANNEL_2: { LPTIM1->CCER  &= ~TIM_CCER_OC2_MASK;
                                  LPTIM1->CCMR1 &= ~TIM_CCMR1_OC2_MASK; } break;  // Clear config for OC2
            case TIM_CHANNEL_3: { LPTIM1->CCER  &= ~TIM_CCER_OC3_MASK;
                                  LPTIM1->CCMR2 &= ~TIM_CCMR2_OC3_MASK; } break;  // Clear config for OC3
            case TIM_CHANNEL_4: { LPTIM1->CCER  &= ~TIM_CCER_OC4_MASK;
                                  LPTIM1->CCMR2 &= ~TIM_CCMR2_OC4_MASK; } break;  // Clear config for OC4
            default: break;
        }
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
      #if defined(TIM_DRIVER_SUPPORT_TIM1_CFG) || defined(TIM_DRIVER_SUPPORT_TIM8_CFG)
        switch(Channel & TIM_CHANNEL_MASK)
      #else
        switch(Channel)
      #endif
        {
            case TIM_CHANNEL_1: { m_pTim->CCER  &= ~TIM_CCER_OC1_MASK;
                                  m_pTim->CCMR1 &= ~TIM_CCMR1_OC1_MASK; } break;  // Clear config for OC1
            case TIM_CHANNEL_2: { m_pTim->CCER  &= ~TIM_CCER_OC2_MASK;
                                  m_pTim->CCMR1 &= ~TIM_CCMR1_OC2_MASK; } break;  // Clear config for OC2
            case TIM_CHANNEL_3: { m_pTim->CCER  &= ~TIM_CCER_OC3_MASK;
                                  m_pTim->CCMR2 &= ~TIM_CCMR2_OC3_MASK; } break;  // Clear config for OC3
            case TIM_CHANNEL_4: { m_pTim->CCER  &= ~TIM_CCER_OC4_MASK;
                                  m_pTim->CCMR2 &= ~TIM_CCMR2_OC4_MASK; } break;  // Clear config for OC4
            default: break;
        }
      #endif
    }
}
#endif

//-------------------------------------------------------------------------------------------------
//
//  Name:           SetCompareChannel
//
//  Parameter(s):   Channel             ID of channel
//  Return:         None
//
//  Description:    Set the value for the compare channel
//
//-------------------------------------------------------------------------------------------------
#if (TIM_DRIVER_SUPPORT_COMPARE_CFG == DEF_ENABLED)
void TIM_Driver::SetCompareChannel(TIM_Compare_e Channel, uint32_t Value)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_COMPARE_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        switch(Channel)
        {
            case TIM_CHANNEL_1: { LPTIM1->CCR1 = Value; } break;
            case TIM_CHANNEL_2: { LPTIM1->CCR2 = Value; } break;
            case TIM_CHANNEL_3: { LPTIM1->CCR3 = Value; } break;
            case TIM_CHANNEL_4: { LPTIM1->CCR4 = Value; } break;
            default: break;
        }
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        switch(int(Channel & TIM_CHANNEL_MASK))
        {
            case TIM_CHANNEL_1: { m_pTim->CCR1 = Value; } break;
            case TIM_CHANNEL_2: { m_pTim->CCR2 = Value; } break;
            case TIM_CHANNEL_3: { m_pTim->CCR3 = Value; } break;
            case TIM_CHANNEL_4: { m_pTim->CCR4 = Value; } break;
            default: break;
        }
      #endif
    }
}
#endif

//-------------------------------------------------------------------------------------------------
//
//  Name:           EnableCompareChannel
//
//  Parameter(s):   Channel             ID of channel
//  Return:         None
//
//  Description:    Enable the compare channel
//
//-------------------------------------------------------------------------------------------------
#if (TIM_DRIVER_SUPPORT_COMPARE_CFG == DEF_ENABLED)
void TIM_Driver::EnableCompareChannel(TIM_Compare_e Channel)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_COMPARE_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        switch(Channel)
        {
            case TIM_CHANNEL_1: { LPTIM1->CCER |= TIM_CCER_CC1E; } break;
            case TIM_CHANNEL_2: { LPTIM1->CCER |= TIM_CCER_CC2E; } break;
            case TIM_CHANNEL_3: { LPTIM1->CCER |= TIM_CCER_CC3E; } break;
            case TIM_CHANNEL_4: { LPTIM1->CCER |= TIM_CCER_CC4E; } break;
            default: break;
        }
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        switch(Channel)
        {
            case TIM_CHANNEL_1:  { m_pTim->CCER |= TIM_CCER_CC1E;  } break;
            case TIM_CHANNEL_2:  { m_pTim->CCER |= TIM_CCER_CC2E;  } break;
            case TIM_CHANNEL_3:  { m_pTim->CCER |= TIM_CCER_CC3E;  } break;
            case TIM_CHANNEL_4:  { m_pTim->CCER |= TIM_CCER_CC4E;  } break;
          #if defined(TIM_DRIVER_SUPPORT_TIM1_CFG) || defined(TIM_DRIVER_SUPPORT_TIM8_COMPARE_CFG)
            case TIM_CHANNEL_1N: { m_pTim->CCER |= TIM_CCER_CC1NE; } break;
            case TIM_CHANNEL_2N: { m_pTim->CCER |= TIM_CCER_CC2NE; } break;
            case TIM_CHANNEL_3N: { m_pTim->CCER |= TIM_CCER_CC3NE; } break;
          #endif
            default: break;
        }
      #endif
    }
}
#endif

//-------------------------------------------------------------------------------------------------
//
//  Name:           DisableCompareChannel
//
//  Parameter(s):   Channel             ID of channel
//  Return:         None
//
//  Description:    Disable the compare channel
//
//-------------------------------------------------------------------------------------------------
#if (TIM_DRIVER_SUPPORT_COMPARE_CFG == DEF_ENABLED)
void TIM_Driver::DisableCompareChannel(TIM_Compare_e Channel)
{
  #if (TIM_DRIVER_SUPPORT_LPTIM1_COMPARE_CFG == DEF_ENABLED)
    if(((LPTIM_TypeDef*)m_pTim) == LPTIM1)
    {
        switch(Channel)
        {
            case TIM_CHANNEL_1: { LPTIM1->CCER &= ~TIM_CCER_CC1E; } break;
            case TIM_CHANNEL_2: { LPTIM1->CCER &= ~TIM_CCER_CC2E; } break;
            case TIM_CHANNEL_3: { LPTIM1->CCER &= ~TIM_CCER_CC3E; } break;
            case TIM_CHANNEL_4: { LPTIM1->CCER &= ~TIM_CCER_CC4E; } break;
            default: break;
        }
    }
    else
  #endif
    {
      #if (TIM_DRIVER_SUPPORT_ANY_TIM1_TO_TIM17_CFG == DEF_ENABLED)
        switch(Channel)
        {
            case TIM_CHANNEL_1:  { m_pTim->CCER &= ~TIM_CCER_CC1E;  } break;
            case TIM_CHANNEL_2:  { m_pTim->CCER &= ~TIM_CCER_CC2E;  } break;
            case TIM_CHANNEL_3:  { m_pTim->CCER &= ~TIM_CCER_CC3E;  } break;
            case TIM_CHANNEL_4:  { m_pTim->CCER &= ~TIM_CCER_CC4E;  } break;
       #if defined(TIM_DRIVER_SUPPORT_TIM1_CFG) || defined(TIM_DRIVER_SUPPORT_TIM8_CFG)
            case TIM_CHANNEL_1N: { m_pTim->CCER &= ~TIM_CCER_CC1NE; } break;
            case TIM_CHANNEL_2N: { m_pTim->CCER &= ~TIM_CCER_CC2NE; } break;
            case TIM_CHANNEL_3N: { m_pTim->CCER &= ~TIM_CCER_CC3NE; } break;
       #endif
            default: break;
        }
      #endif
    }
}
#endif

//-------------------------------------------------------------------------------------------------
//
//  Name:           GetTimerPointer
//
//  Parameter(s):   None
//  Return:         TIM_TypeDef*    Pointer on the timer module
//
//  Description:    Return the pointer on the timer
//
//-------------------------------------------------------------------------------------------------
TIM_TypeDef* TIM_Driver::GetTimerPointer(void)
{
    return m_pTim;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           IRQ_Handler
//
//  Parameter(s):   TIM_CallbackType_e Type			Can be any type in enum
//  Return:         None
//
//  Description:    Return the pointer on the timer
//
//-------------------------------------------------------------------------------------------------
void TIM_Driver::IRQ_Handler(TIM_CallbackType_e Type)
{
	if(m_pCallBack != nullptr)
	{
		if(Type == TIM_MATCH)
		{
			// need to discriminate the match
		}
		
		m_pCallBack(Type);
	}
}

//-------------------------------------------------------------------------------------------------

#endif // (USE_TIM_DRIVER == DEF_ENABLED)
