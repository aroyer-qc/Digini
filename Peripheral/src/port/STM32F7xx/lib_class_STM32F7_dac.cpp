//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32F7_dac.cpp
//
//-------------------------------------------------------------------------------------------------
//
// Copyright(c) 2023 Alain Royer.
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

#define DAC_DRIVER_GLOBAL
#include "./lib_digini.h"
#undef DAC_DRIVER_GLOBAL

//-------------------------------------------------------------------------------------------------

#if (USE_DAC_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------
//
//  Function name:  Initialize
//
//  Parameter(s):   None
//  Return:         None
//
//  Description:    Initialize the DAC
//
//-------------------------------------------------------------------------------------------------
void DAC_Driver::Initialize(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_DACEN);
    (void)RCC->APB1ENR;

  #if (DAC_DRIVER_CHANNEL_1_CFG == DEF_ENABLED)
    InitializeChannel(DAC_INFO_CHANNEL_1, DAC_CHANNEL_1);
  #endif
  #if (DAC_DRIVER_CHANNEL_2_CFG == DEF_ENABLED)
    InitializeChannel(DAC_INFO_CHANNEL_2, DAC_CHANNEL_2);
  #endif
    m_State = SYS_READY;
    m_IsItInitialize = true;
}

void DAC_Driver::InitializeChannel(DAC_InfoID_e Index, uint32_t Channel)
{
    const DAC_Info_t& Info = m_Info[Index];

    IO_PinInit(Info.IO_Channel);
    CLEAR_BIT(DAC->CR, (DAC_CR_EN1 | DAC_CR_DMAEN1) << Channel);
    MODIFY_REG(DAC->CR, (DAC_CR_BOFF1 | DAC_CR_TEN1 | DAC_CR_TSEL1 | DAC_CR_WAVE1 | DAC_CR_MAMP1) << Channel,
                        (Info.OutputBuffer | Info.TriggerSource) << Channel);

  #if (DAC_DRIVER_SUPPORT_DMA_CFG == DEF_ENABLED)
    if(Info.DMA_Info.ConfigAndChannel != DMA_DISABLED)
    {
        if(m_IsItInitialize)
        {
            m_DMA[Index].Disable();
            while(Info.DMA_Info.pDMA->CR & DMA_SxCR_EN) {}
            m_DMA[Index].ClearFlag();
        }

        DMA_Info_t DMA_Info = Info.DMA_Info;
        m_DMA[Index].Initialize(&DMA_Info);
        m_DMA[Index].SetDestination((void*)(uintptr_t(Channel == DAC_CHANNEL_1 ? &DAC->DHR12R1 : &DAC->DHR12R2) + Info.Alignment));
    }
  #endif
}

int DAC_Driver::ChannelIndex(uint8_t Channel)
{
  #if (DAC_DRIVER_CHANNEL_1_CFG == DEF_ENABLED)
    if(Channel == DAC_CHANNEL_1) return DAC_INFO_CHANNEL_1;
  #endif
  #if (DAC_DRIVER_CHANNEL_2_CFG == DEF_ENABLED)
    if(Channel == DAC_CHANNEL_2) return DAC_INFO_CHANNEL_2;
  #endif
    return -1;
}

//-------------------------------------------------------------------------------------------------
//
//   Function name: Start
//
//   Parameter(s):  uint8_t     Channel
//   Return value:  none
//
//   Description:   Will start the DAC specified channel.
//
//-------------------------------------------------------------------------------------------------
void DAC_Driver::Start(uint8_t Channel)
{
    if(!m_IsItInitialize || ChannelIndex(Channel) < 0)
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }
    DAC->CR |= DAC_CR_EN1 << Channel;

  #if (DAC_DRIVER_CHANNEL_1_CFG == DEF_ENABLED)
    if(Channel == DAC_CHANNEL_1)
    {
        if((DAC->CR & (DAC_CR_TEN1 | DAC_CR_TSEL1)) == DAC_TRIGGER_SOFTWARE)                     // Check if software trigger enabled
        {
            DAC->SWTRIGR |= DAC_SWTRIGR_SWTRIG1;                                                 // Enable the selected DAC software conversion
        }
    }
  #endif
  #if (DAC_DRIVER_CHANNEL_2_CFG == DEF_ENABLED)
    if(Channel == DAC_CHANNEL_2)
    {
        if((DAC->CR & (DAC_CR_TEN2 | DAC_CR_TSEL2)) == (DAC_TRIGGER_SOFTWARE << Channel))       // Check if software trigger enabled
        {
            DAC->SWTRIGR |= DAC_SWTRIGR_SWTRIG2;                                                // Enable the selected DAC software conversion
        }
    }
  #endif
    m_State = SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//   Function name: Stop
//
//   Parameter(s):  uint8_t     Channel
//
//   Return value:  none
//
//   Description:   Will stop the DAC specified channel.
//
//-------------------------------------------------------------------------------------------------
void DAC_Driver::Stop(uint8_t Channel)
{
    if(!m_IsItInitialize || ChannelIndex(Channel) < 0)
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }
    DAC->CR &= ~(DAC_CR_EN1 << Channel);
    m_State = SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//   Function name: Stop
//
//   Parameter(s):  uint8_t     Channel         (DAC_CHANNEL_1 or DAC_CHANNEL_2)
//                  uint16_t    Data            Data to be loaded in the channel.
//                  uint32_t    Alignment
//                                  Value are:
//                                      DAC_ALIGN_8B_RIGHT    8 bits right data alignment
//                                      DAC_ALIGN_12B_LEFT    12 bits left data alignment
//                                      DAC_ALIGN_12B_RIGHT   12 bits right data alignment
//
//   Return value:  none
//
//   Description:    Set the specified value for DAC channel
//
//-------------------------------------------------------------------------------------------------
void DAC_Driver::SetValue(uint8_t Channel, uint16_t Data, uint32_t Alignment)
{
    int Index = ChannelIndex(Channel);

    if((m_IsItInitialize == false) || (Index < 0))
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }

    if(Alignment == DAC_ALIGN_CONFIGURED)
    {
        Alignment = m_Info[Index].Alignment;
    }

    if((Alignment != DAC_ALIGN_12B_RIGHT) && (Alignment != DAC_ALIGN_12B_LEFT) && (Alignment != DAC_ALIGN_8B_RIGHT))
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }

    uintptr_t Register = uintptr_t(Channel == DAC_CHANNEL_1 ? &DAC->DHR12R1 : &DAC->DHR12R2) + Alignment;
    *reinterpret_cast<volatile uint32_t*>(Register) = Data;
    m_State = SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//   Function name: Start_DMA
//
//   Parameter(s):  uint8_t     Channel
//
//   Return value:  none
//
//   Description:
//
//-------------------------------------------------------------------------------------------------
#if (DAC_DRIVER_SUPPORT_DMA_CFG == DEF_ENABLED)
void DAC_Driver::Start_DMA(uint8_t Channel, uint16_t* pData, size_t Length, uint32_t Alignment)
{
    int Index = ChannelIndex(Channel);

    if((m_IsItInitialize == false) || (Index < 0) || (pData == nullptr) || (Length == 0) || (Length > 65535))
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }

    if(Alignment == DAC_ALIGN_CONFIGURED)
    {
        Alignment = m_Info[Index].Alignment;
    }

    if((Alignment != DAC_ALIGN_12B_RIGHT) && (Alignment != DAC_ALIGN_12B_LEFT) && (Alignment != DAC_ALIGN_8B_RIGHT))
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }

    if(m_Info[Index].DMA_Info.ConfigAndChannel == DMA_DISABLED)
    {
        m_State = SYS_NOT_SUPPORTED;
        return;
    }

    DMA_Driver& DMA = m_DMA[Index];
    CLEAR_BIT(DAC->CR, (DAC_CR_DMAEN1 | DAC_CR_EN1) << Channel);
    DMA.Disable();
    while(m_Info[Index].DMA_Info.pDMA->CR & DMA_SxCR_EN) {}
    DMA.ClearFlag();
    uintptr_t Register = uintptr_t(Channel == DAC_CHANNEL_1 ? &DAC->DHR12R1 : &DAC->DHR12R2) + Alignment;
    DMA.SetTransfer(pData, reinterpret_cast<void*>(Register), Length);
    SCB_CleanDCache_by_Addr(reinterpret_cast<uint32_t*>(pData), int32_t(Length * sizeof(*pData)));
    DMA.Enable();
    SET_BIT(DAC->CR, DAC_CR_DMAEN1 << Channel);
    m_State = SYS_READY;
    Start(Channel);
}
#endif

//-------------------------------------------------------------------------------------------------
//
//   Function name: Stop_DMA
//
//   Parameter(s):  uint8_t     Channel
//
//   Return value:  none
//
//   Description:   Disables DAC and stop conversion of channel.
//
//-------------------------------------------------------------------------------------------------
#if (DAC_DRIVER_SUPPORT_DMA_CFG == DEF_ENABLED)
void DAC_Driver::Stop_DMA(uint8_t Channel)
{
    int Index = ChannelIndex(Channel);

    if((m_IsItInitialize == false) || (Index < 0))
    {
        m_State = SYS_INVALID_PARAMETER;
        return;
    }

    if(m_Info[Index].DMA_Info.ConfigAndChannel == DMA_DISABLED)
    {
        m_State = SYS_NOT_SUPPORTED;
        return;
    }

    CLEAR_BIT(DAC->CR, (DAC_CR_DMAEN1 | DAC_CR_EN1 | DAC_CR_DMAUDRIE1) << Channel);
    m_DMA[Index].Disable();
    while(m_Info[Index].DMA_Info.pDMA->CR & DMA_SxCR_EN) {}
    m_DMA[Index].ClearFlag();
    m_State = SYS_READY;
}
#endif

SystemState_e DAC_Driver::GetStatus(void)
{
    return m_State;
}

//-------------------------------------------------------------------------------------------------
//
//  Function name:
//
//  Parameter(s):   none.
//
//  Return:         none.
//
//  Description:    Handle DAC streaming.
//
//  Note(s):        1. This is a ISR.
//
//-------------------------------------------------------------------------------------------------

/**
  * @brief  Handles DAC interrupt request
  *         This function uses the interruption of DMA
  *         underrun.
  * @param  hdac pointer to a DAC_HandleTypeDef structure that contains
  *         the configuration information for the specified DAC.
  * @retval None
  */
  #if 0
void HAL_DAC_IRQHandler(DAC_HandleTypeDef *hdac)
{
  if (__HAL_DAC_GET_IT_SOURCE(hdac, DAC_IT_DMAUDR1))
  {
    /* Check underrun flag of DAC channel 1 */
    if (__HAL_DAC_GET_FLAG(hdac, DAC_FLAG_DMAUDR1))
    {
      /* Change DAC state to error state */
      hdac->State = HAL_DAC_STATE_ERROR;

      /* Set DAC error code to channel1 DMA underrun error */
      SET_BIT(hdac->ErrorCode, HAL_DAC_ERROR_DMAUNDERRUNCH1);

      /* Clear the underrun flag */
      __HAL_DAC_CLEAR_FLAG(hdac, DAC_FLAG_DMAUDR1);

      /* Disable the selected DAC channel1 DMA request */
      CLEAR_BIT(hdac->Instance->CR, DAC_CR_DMAEN1);

      /* Error callback */
#if (USE_HAL_DAC_REGISTER_CALLBACKS == 1)
      hdac->DMAUnderrunCallbackCh1(hdac);
#else
      HAL_DAC_DMAUnderrunCallbackCh1(hdac);
#endif /* USE_HAL_DAC_REGISTER_CALLBACKS */
    }
  }

#if defined(DAC_CHANNEL2_SUPPORT)
  if (__HAL_DAC_GET_IT_SOURCE(hdac, DAC_IT_DMAUDR2))
  {
    /* Check underrun flag of DAC channel 2 */
    if (__HAL_DAC_GET_FLAG(hdac, DAC_FLAG_DMAUDR2))
    {
      /* Change DAC state to error state */
      hdac->State = HAL_DAC_STATE_ERROR;

      /* Set DAC error code to channel2 DMA underrun error */
      SET_BIT(hdac->ErrorCode, HAL_DAC_ERROR_DMAUNDERRUNCH2);

      /* Clear the underrun flag */
      __HAL_DAC_CLEAR_FLAG(hdac, DAC_FLAG_DMAUDR2);

      /* Disable the selected DAC channel2 DMA request */
      CLEAR_BIT(hdac->Instance->CR, DAC_CR_DMAEN2);

      /* Error callback */
#if (USE_HAL_DAC_REGISTER_CALLBACKS == 1)
      hdac->DMAUnderrunCallbackCh2(hdac);
#else
      HAL_DACEx_DMAUnderrunCallbackCh2(hdac);
#endif /* USE_HAL_DAC_REGISTER_CALLBACKS */
    }
  }
#endif /* DAC_CHANNEL2_SUPPORT */
}
#endif

void DAC_ISR_Handler(void)
{
}


















#if 0

/**
  * @brief  Configures the selected DAC channel.
  * @param  hdac pointer to a DAC_HandleTypeDef structure that contains
  *         the configuration information for the specified DAC.
  * @param  sConfig DAC configuration structure.
  * @param  Channel The selected DAC channel.
  *          This parameter can be one of the following values:
  *            @arg DAC_CHANNEL_1: DAC Channel1 selected
  *            @arg DAC_CHANNEL_2: DAC Channel2 selected
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_DAC_ConfigChannel(DAC_HandleTypeDef *hdac, DAC_ChannelConfTypeDef *sConfig, uint32_t Channel)
{
  uint32_t tmpreg1;
  uint32_t tmpreg2;

  /* Check the DAC parameters */
  assert_param(IS_DAC_TRIGGER(sConfig->DAC_Trigger));
  assert_param(IS_DAC_OUTPUT_BUFFER_STATE(sConfig->DAC_OutputBuffer));
  assert_param(IS_DAC_CHANNEL(Channel));

  /* Process locked */
  __HAL_LOCK(hdac);

  /* Change DAC state */
  hdac->State = HAL_DAC_STATE_BUSY;

  /* Get the DAC CR value */
  tmpreg1 = hdac->Instance->CR;
  /* Clear BOFFx, TENx, TSELx, WAVEx and MAMPx bits */
  tmpreg1 &= ~(((uint32_t)(DAC_CR_MAMP1 | DAC_CR_WAVE1 | DAC_CR_TSEL1 | DAC_CR_TEN1 | DAC_CR_BOFF1)) << (Channel & 0x10UL));
  /* Configure for the selected DAC channel: buffer output, trigger */
  /* Set TSELx and TENx bits according to DAC_Trigger value */
  /* Set BOFFx bit according to DAC_OutputBuffer value */
  tmpreg2 = (sConfig->DAC_Trigger | sConfig->DAC_OutputBuffer);
  /* Calculate CR register value depending on DAC_Channel */
  tmpreg1 |= tmpreg2 << (Channel & 0x10UL);
  /* Write to DAC CR */
  hdac->Instance->CR = tmpreg1;
  /* Disable wave generation */
  CLEAR_BIT(hdac->Instance->CR, (DAC_CR_WAVE1 << (Channel & 0x10UL)));

  /* Change DAC state */
  hdac->State = HAL_DAC_STATE_READY;

  /* Process unlocked */
  __HAL_UNLOCK(hdac);

  /* Return function status */
  return HAL_OK;
}





HAL_StatusTypeDef HAL_DAC_RegisterCallback(DAC_HandleTypeDef *hdac, HAL_DAC_CallbackIDTypeDef CallbackID,
                                           pDAC_CallbackTypeDef pCallback)

#endif


//-------------------------------------------------------------------------------------------------

#endif // (USE_DAC_DRIVER == DEF_ENABLED)

