//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_STM32L4_adc.cpp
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

#if 0

single conversion

handle start
offer polling, but if call back is set then enable the interrupt
External trigger


single conversion, continuous mode

offer polling, but if call back is set then enable the interrupt


multiple conversion, continuous mode

Channel-wise programmable sampling time
DMA!!!
Configurable delay




#endif


//-------------------------------------------------------------------------------------------------
// Include file(s)
//-------------------------------------------------------------------------------------------------

#define ADC_DRIVER_GLOBAL
#include "./lib_digini.h"
#undef  ADC_DRIVER_GLOBAL

//-------------------------------------------------------------------------------------------------

#if (USE_ADC_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------
// Define(s)
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
// const(s)
//-------------------------------------------------------------------------------------------------

const ADC_Info_t ADC_Driver::m_ConstInfo[NB_OF_ADC_DRIVER] =
{
    ADC_DEF(EXPAND_X_ADC_AS_STRUCT_DATA)
};

const ADC_ChannelInfo_t ADC_Driver::m_ConstChannelInfo[NB_OF_ADC_CHANNEL] =
{
    ADC_CHANNEL_DEF(EXPAND_X_ADC_CHANNEL_AS_STRUCT_DATA)
};

//-------------------------------------------------------------------------------------------------
// Variable(s)
//-------------------------------------------------------------------------------------------------

bool ADC_Driver::m_CommonIsItInitialize = false;

//-------------------------------------------------------------------------------------------------
//
//   Class: ADC_Driver
//
//
//   Description:   Class to handle ADC_Driver
//
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
//
//   Constructor:   ADC_Driver
//
//   Parameter(s):  ADC_ID_e
//
//   Description:   Initializes the ADC_ID peripheral according to the specified Parameters
//
//-------------------------------------------------------------------------------------------------
ADC_Driver::ADC_Driver(ADC_ID_e ADC_ID)
{
    m_IsItInitialize = false;

    m_NumberOfChannel          = 0;
    m_NumberOfInjectedChannel  = 0;
    m_LastConvertedValue       = 0;
    m_pCallback                = nullptr;
    m_CallBackType             = ADC_CALLBACK_NONE;

    m_pInfo = (ADC_Info_t*)&m_ConstInfo[ADC_ID];
    m_State = SYS_DEVICE_NOT_PRESENT;
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       Initialize
//
//  Parameter(s):   None
//  Return:         none
//
//  Description:    Initializes the ADCx peripheral according to the specified parameters in the
//                  ADC configuration file.
//  Note(s):        This function is used to configure the global features of the ADC
//                      - Clock Prescaler
//                      - Resolution
//                      - Data Alignment
//                      - Number of conversion
//                  however, the rest of the configuration parameters are specific to the regular
//                  channels group (scan mode activation, continuous mode activation, External
//                  trigger source and edge, DMA continuous request after the last transfer and End
//                  of conversion selection).
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::Initialize(void)
{
    if(m_IsItInitialize == false)
    {
        m_IsItInitialize = true;

        // Clock and interrupt are shared by all ADCs and can only be set while every ADC is disabled
        if(m_CommonIsItInitialize == false)
        {
            m_CommonIsItInitialize = true;

            SET_BIT(RCC->AHB2ENR, RCC_AHB2ENR_ADCEN);
            MODIFY_REG(ADC_COMMON_REGISTER->CCR, ADC_CCR_CKMODE | ADC_CCR_PRESC, ADC_COMMON_CLOCK_PRESCALER_CFG);
            ISR_Init(ADC1_2_IRQn, m_pInfo->PreempPrio);
        }

        // Exit deep power down and start the internal voltage regulator
        MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_DEEPPWD | ADC_CR_PROPERTY_BITS, 0);
        MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_PROPERTY_BITS, ADC_CR_ADVREGEN);
        LIB_Delay_uSec(ADC_REGULATOR_STARTUP_TIME_US);

        m_State = Calibrate();

        // No channel and no ranking in both regular and injected conversion
        m_pInfo->pADCx->SQR1 = 0;
        m_pInfo->pADCx->SQR2 = 0;
        m_pInfo->pADCx->SQR3 = 0;
        m_pInfo->pADCx->SQR4 = 0;
        m_pInfo->pADCx->JSQR = 0;

        m_pInfo->pADCx->SMPR1  = 0;
        m_pInfo->pADCx->SMPR2  = 0;
        m_pInfo->pADCx->DIFSEL = 0;                         // All channels single-ended

        // Resolution, alignment, continuous, discontinuous and overrun mode. Software trigger.
        m_pInfo->pADCx->CFGR = m_pInfo->CFGR_Common | ADC_REG_TRIG_EXT_NONE | ADC_REG_TRIG_EXT_EDGE_NONE;
    }
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       Calibrate
//
//  Parameter(s):   None
//  Return:         SystemState_e   SYS_READY or SYS_TIME_OUT
//
//  Description:    Run the single-ended calibration. ADC must be disabled.
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::Calibrate(void)
{
    MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_ADCALDIF | ADC_CR_PROPERTY_BITS, ADC_CR_ADCAL);

    for(uint32_t Count = 0; Count < ADC_READY_TIMEOUT_COUNT; Count++)
    {
        if((m_pInfo->pADCx->CR & ADC_CR_ADCAL) == 0)
        {
            return SYS_READY;
        }
    }

    return SYS_TIME_OUT;
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       Enable
//
//  Parameter(s):   None
//  Return:         SystemState_e   SYS_READY or SYS_TIME_OUT
//
//  Description:    Enable the ADC if needed and wait until it is ready to convert.
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::Enable(void)
{
    if((m_pInfo->pADCx->CR & ADC_CR_ADEN) != 0)
    {
        return SYS_READY;
    }

    m_pInfo->pADCx->ISR = ADC_ISR_ADRDY;                    // Flags are cleared by writing 1
    MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_PROPERTY_BITS, ADC_CR_ADEN);

    for(uint32_t Count = 0; Count < ADC_READY_TIMEOUT_COUNT; Count++)
    {
        if((m_pInfo->pADCx->ISR & ADC_ISR_ADRDY) != 0)
        {
            return SYS_READY;
        }
    }

    return SYS_TIME_OUT;
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       SetSampleTime
//
//  Parameter(s):   pChannel        Channel information
//  Return:         None
//
//  Description:    Set the sample time of a channel. SMPR1 holds channel 0 to 9, SMPR2 10 to 18.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::SetSampleTime(const ADC_ChannelInfo_t* pChannel)
{
    volatile uint32_t* pRegister = &(&m_pInfo->pADCx->SMPR1)[pChannel->Channel / ADC_SMPR_CHANNELS_PER_REGISTER];
    uint32_t           Shift     = (pChannel->Channel % ADC_SMPR_CHANNELS_PER_REGISTER) * ADC_SMPR_FIELD_SIZE;

    MODIFY_REG(*pRegister, SMPR_SMP_SET << Shift, uint32_t(pChannel->SampleTime) << Shift);
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       StartSingleConversion
//
//  Parameter(s):   Channel         Channel to convert
//  Return:         None
//
//  Description:    Replace the regular sequence by this channel only and start one conversion.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::StartSingleConversion(ADC_ChannelID_e Channel)
{
    const ADC_ChannelInfo_t* pChannel = &m_ConstChannelInfo[Channel];

    SetSampleTime(pChannel);

    // Sequence length L = 0 (1 conversion), rank 1 = channel
    m_pInfo->pADCx->SQR1 = pChannel->Channel << ADC_SQR1_SQ1_Pos;
    m_NumberOfChannel    = 0;

    if(Enable() != SYS_READY)
    {
        m_State = SYS_TIME_OUT;
        return;
    }

    m_pInfo->pADCx->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;
    MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_PROPERTY_BITS, ADC_CR_ADSTART);

    m_State = SYS_BUSY;
}

//-------------------------------------------------------------------------------------------------
//
//  Function:       GetStatusSingleConversion
//
//  Parameter(s):   None
//  Return:         SystemState_e   SYS_BUSY until the conversion is completed
//
//  Description:    Poll the single conversion and latch the result when completed.
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::GetStatusSingleConversion(void)
{
    if(m_State != SYS_BUSY)
    {
        return m_State;
    }

    if((m_pInfo->pADCx->ISR & ADC_ISR_EOC) == 0)
    {
        return SYS_BUSY;
    }

    m_LastConvertedValue = uint16_t(m_pInfo->pADCx->DR);   // Reading DR clears EOC
    m_pInfo->pADCx->ISR  = ADC_ISR_EOS;

    m_State = SYS_READY;
    return SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           RegisterCallback
//
//  Parameter(s):   pCallback       Callback pointer
//                  None
//
//  Description:    Register callback for user code in ISR
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::RegisterCallBack(CallbackInterface* pCallback)
{
    m_pCallback = pCallback;
}

//-------------------------------------------------------------------------------------------------
//
//  Name:           EnableCallbackType
//
//  Parameter(s):   CallBackType    Type if the ISR callback
//                  pContext        Context for ISR
//  Return:         None
//
//  Description:    Enable the type of interrupt for the callback.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::EnableCallbackType(int CallBackType, void* pContext)
{
    switch(CallBackType)
    {
        case ADC_CALLBACK_CONVERSION_COMPLETED:
        {
            m_pContextConversionCompleted = pContext;
            m_CallBackType |= CallBackType;
            SET_BIT(m_pInfo->pADCx->IER, ADC_IER_EOSIE);
        }
        break;

        case ADC_CALLBACK_INJECTED_CONVERSION_COMPLETED:
        {
            m_pContextConversionInjectionCompleted = pContext;
            m_CallBackType |= CallBackType;
            SET_BIT(m_pInfo->pADCx->IER, ADC_IER_JEOSIE);
        }
        break;

        case ADC_CALLBACK_ERROR:
        {
            m_pContextERROR = pContext;
            m_CallBackType |= CallBackType;
            SET_BIT(m_pInfo->pADCx->IER, ADC_IER_OVRIE);
        }
        break;

        default: break;
    }
}

//-------------------------------------------------------------------------------------------------
//
//   Function:      GetStatus
//
//   Parameter(s):  None
//   Return Value:  SystemState_e
//
//   Description:   Return general status of the driver
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::GetStatus(void)
{
    return m_State;
}

//-------------------------------------------------------------------------------------------------
//
//   Function:      AddChannelToGroup
//
//   Parameter(s):  ChannelID
//                  Rank                The rank in the regular group sequencer.
//                                      This parameter must be between 1 to 16.
//   Return Value:  SystemState_e
//
//   Description:   Initializes the channel specified by ADC_Channel ID
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::AddChannelToGroup(ADC_ChannelID_e ChannelID, uint8_t Rank)
{
    if((ChannelID >= NB_OF_ADC_CHANNEL) || (Rank == 0) || (Rank > ADC_NUMBER_OF_RANK_FOR_CONVERSION))
    {
        return SYS_INVALID_PARAMETER;
    }

    ADC_ChannelInfo_t* pChannel = (ADC_ChannelInfo_t*)&m_ConstChannelInfo[uint32_t(ChannelID)];

    m_pChannelInfo[Rank - 1] = pChannel;
    IO_PinInit(pChannel->IO_ID);
    SetSampleTime(pChannel);

    // SQR1 to SQR4 are contiguous, rank 1 is in SQR1 slot 1 (slot 0 is the length)
    volatile uint32_t* pRegister = &(&m_pInfo->pADCx->SQR1)[Rank / ADC_SQR_RANKS_PER_REGISTER];
    uint32_t           Shift     = (Rank % ADC_SQR_RANKS_PER_REGISTER) * ADC_SQR_FIELD_SIZE;

    MODIFY_REG(*pRegister, SQR_SQ_SET << Shift, pChannel->Channel << Shift);

    if(Rank > m_NumberOfChannel)
    {
        m_NumberOfChannel = Rank;
    }

    MODIFY_REG(m_pInfo->pADCx->SQR1, ADC_SQR1_L, uint32_t(m_NumberOfChannel - 1) << ADC_SQR1_L_Pos);

    return SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//   Function:      StartConversion
//
//   Parameter(s):  None
//   Return Value:  None
//
//   Description:   Enables the selected ADC software start conversion of the regular channels.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::StartConversion(void)
{
    if(Enable() != SYS_READY)
    {
        m_State = SYS_TIME_OUT;
        return;
    }

    m_pInfo->pADCx->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;
    MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_PROPERTY_BITS, ADC_CR_ADSTART);
}

//-------------------------------------------------------------------------------------------------
//
//   Function:      AddInjectedChannelToGroup
//
//   Parameter(s):  ChannelID
//                  Rank                The rank in the injected group sequencer (1 to 4).
//   Return Value:  SystemState_e
//
//   Description:   Add a channel to the injected group. Software trigger.
//
//-------------------------------------------------------------------------------------------------
SystemState_e ADC_Driver::AddInjectedChannelToGroup(ADC_ChannelID_e ChannelID, uint8_t Rank)
{
    if((ChannelID >= NB_OF_ADC_CHANNEL) || (Rank == 0) || (Rank > ADC_NUMBER_OF_RANK_FOR_INJECTED_CONVERSION))
    {
        return SYS_INVALID_PARAMETER;
    }

    ADC_ChannelInfo_t* pChannel = (ADC_ChannelInfo_t*)&m_ConstChannelInfo[uint32_t(ChannelID)];

    m_pInjectedChannelInfo[Rank - 1] = pChannel;
    IO_PinInit(pChannel->IO_ID);
    SetSampleTime(pChannel);

    uint32_t Shift = ADC_JSQR_JSQ1_Pos + ((Rank - 1) * ADC_SQR_FIELD_SIZE);

    if(Rank > m_NumberOfInjectedChannel)
    {
        m_NumberOfInjectedChannel = Rank;
    }

    MODIFY_REG(m_pInfo->pADCx->JSQR, (SQR_SQ_SET << Shift) | ADC_JSQR_JL,
               (pChannel->Channel << Shift) | (uint32_t(m_NumberOfInjectedChannel - 1) << ADC_JSQR_JL_Pos));

    return SYS_READY;
}

//-------------------------------------------------------------------------------------------------
//
//   Function:      StartInjectedConversion
//
//   Parameter(s):  None
//   Return Value:  None
//
//   Description:   Enables the selected ADC software start conversion of the injected channels.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::StartInjectedConversion(void)
{
    if(Enable() != SYS_READY)
    {
        m_State = SYS_TIME_OUT;
        return;
    }

    m_pInfo->pADCx->ISR = ADC_ISR_JEOC | ADC_ISR_JEOS;
    MODIFY_REG(m_pInfo->pADCx->CR, ADC_CR_PROPERTY_BITS, ADC_CR_JADSTART);
}

//-------------------------------------------------------------------------------------------------
//
//   IRQ Function:  TempSensorVrefintControl
//
//   Parameter(s):  NewState        New state of the temperature sensor and Vrefint channels.
//                                  DEF_ENABLE or DEF_DISABLE
//   Return Value:  None
//
//   Description:   Enables or disables the temperature sensor and Vrefint channels.
//
//   Note(s):       The CCR path bits can only be changed while every ADC is disabled, so call this
//                  after Initialize() and before the first conversion.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::TempSensorVrefintControl(bool NewState)
{
    if(NewState == DEF_ENABLE)
    {
        SET_BIT(ADC_COMMON_REGISTER->CCR, ADC_CCR_TSEN | ADC_CCR_VREFEN);
    }
    else
    {
        CLEAR_BIT(ADC_COMMON_REGISTER->CCR, ADC_CCR_TSEN | ADC_CCR_VREFEN);
    }
}

//-------------------------------------------------------------------------------------------------
//
//   IRQ Function:  VBAT_Control
//
//   Parameter(s):  NewState     New state of the VBAT channel.
//                                  DEF_ENABLE or DEF_DISABLE
//   Return Value:  None
//
//   Description:   Enables or disables the VBAT (Voltage Battery) channel.
//
//   Note(s):       The measured voltage is VBAT / 3. Same CCR restriction as TempSensorVrefintControl.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::VBAT_Control(bool NewState)
{
    if(NewState == DEF_ENABLE)
    {
        SET_BIT(ADC_COMMON_REGISTER->CCR, ADC_CCR_VBATEN);
    }
    else
    {
        CLEAR_BIT(ADC_COMMON_REGISTER->CCR, ADC_CCR_VBATEN);
    }
}

//-------------------------------------------------------------------------------------------------
//
//  IRQ Handler:    EV_IRQHandler
//
//  Description:    This function handles ADCx interrupt request.
//
//  Note(s):        ADC1 and ADC2 share ADC1_2_IRQn, call it for each enabled driver.
//
//-------------------------------------------------------------------------------------------------
void ADC_Driver::IRQHandler()
{
    uint32_t Status = m_pInfo->pADCx->ISR & m_pInfo->pADCx->IER;

    if((Status & ADC_ISR_EOS) != 0)
    {
        m_pInfo->pADCx->ISR = ADC_ISR_EOS;

        if(m_pCallback != nullptr)
        {
            m_pCallback->CallbackFunction(ADC_CALLBACK_CONVERSION_COMPLETED, m_pContextConversionCompleted);
        }
    }

    if((Status & ADC_ISR_JEOS) != 0)
    {
        m_pInfo->pADCx->ISR = ADC_ISR_JEOS;

        if(m_pCallback != nullptr)
        {
            m_pCallback->CallbackFunction(ADC_CALLBACK_INJECTED_CONVERSION_COMPLETED, m_pContextConversionInjectionCompleted);
        }
    }

    if((Status & ADC_ISR_OVR) != 0)
    {
        m_pInfo->pADCx->ISR = ADC_ISR_OVR;

        if(m_pCallback != nullptr)
        {
            m_pCallback->CallbackFunction(ADC_CALLBACK_ERROR, m_pContextERROR);
        }
    }
}

//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------

#endif // (USE_ADC_DRIVER == DEF_ENABLED)
