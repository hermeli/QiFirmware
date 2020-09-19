/**
  ******************************************************************************
  * @file    main.c
  * @author  MCD Application Team
  * @version V4.0.0
  * @date    21-January-2013
  * @brief   Virtual Com Port Demo main file
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2013 STMicroelectronics</center></h2>
  *
  * Licensed under MCD-ST Liberty SW License Agreement V2, (the "License");
  * You may not use this file except in compliance with the License.
  * You may obtain a copy of the License at:
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * Unless required by applicable law or agreed to in writing, software
  * distributed under the License is distributed on an "AS IS" BASIS,
  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  * See the License for the specific language governing permissions and
  * limitations under the License.
  *
  ******************************************************************************
  */


/* Includes ------------------------------------------------------------------*/
#include "hw_config.h"
#include "sys_config.h"
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_pwr.h"
#include "stm32_it.h"
#include "drv/lld_timer.h"
#include "drv/lld_port.h"
#include "drv/lld_com.h"
#include "drv/hld_com.h"
#include "drv/lld_wdog.h"
#include "stm32l1xx.h"

#include "stm_gpio.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
#define DIM_OF_F(a) (sizeof(a)/sizeof(*a))



/* Private variables ---------------------------------------------------------*/

/* Extern variables ----------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

/* Private functions ---------------------------------------------------------*/
static void DAC_Config(uint16_t dac_voltage);
static void ADC_DMA_Config(void);
static uint32_t ADC_ConvertedValue[16];

// init avg with frameheader
volatile static uint32_t avg[2][15+1] = {{0xFFFFFFFF}, {0xFFFFFFFF}};
volatile static uint8_t avg_send;


uint32_t offset_calibration_cnt = 0;
uint32_t offset_calibration_reload = 0;
uint32_t offset_calibration_value = 0;
bool offset_calibration_finished = false;

void config_offset_calibration(bool calibrate);


/*******************************************************************************
* Function Name  : main.
* Descriptioan    : Main routine.
* Input          : None.
* Output         : None.
* Return         : None.
*******************************************************************************/
int main(void)
{
  Set_System();
  config_offset_calibration(false);
  com_init_f();

  //timer_init_f();
  //wdog_init_f();
  
  DAC_Config(sys_config.range_switch); // (value * 3.3V * 220R / (10k22 * 4095) = ~47.7mV
  ADC_DMA_Config();

  for(;;)
  {
    //timer_start_f(TIMER_ID_TICK, 1 /*ms*/, NULL);

    com_recv_f();
    if (avg_send > 0)
    {
      // avg[avg_send-1][0] = 0xFFFFFFFF; already in init
      com_send_f((char*)avg[avg_send-1], sizeof avg[0]);
      avg_send = 0;
    }
    com_async_response();
    
    
    //wdog_feed_f();

    // wait until timer is off
    //while( timer_running_f(TIMER_ID_TICK) );
  }
}

#ifdef USE_FULL_ASSERT
/*******************************************************************************
* Function Name  : assert_failed
* Description    : Reports the name of the source file and the source line number
*                  where the assert_param error has occurred.
* Input          : - file: pointer to the source file name
*                  - line: assert_param error line source number
* Output         : None
* Return         : None
*******************************************************************************/
void assert_failed(uint8_t* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {}
}
#endif


#define OFFSET_CAL_SWT_EN_GPIOPORT   GPIOA
#define OFFSET_CAL_SWT_EN_GPIOPIN    (1u << 6)

#define OFFSET_CAL_SWT_SEL_GPIOPORT   GPIOA
#define OFFSET_CAL_SWT_SEL_GPIOPIN   (1u << 7)


void config_offset_calibration(bool calibrate)
{
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
  __DSB();  
  GPIO_InitTypeDef gpio = {
    .GPIO_Pin  = OFFSET_CAL_SWT_EN_GPIOPIN | OFFSET_CAL_SWT_SEL_GPIOPIN,
    .GPIO_Mode = GPIO_Mode_OUT,
    .GPIO_OType = GPIO_OType_PP,
    .GPIO_PuPd = GPIO_PuPd_NOPULL,
  };
  GPIO_Init(OFFSET_CAL_SWT_EN_GPIOPORT, &gpio);
  
  // switch the port
  GPIO_SET_OSTATE_F(OFFSET_CAL_SWT_SEL, (calibrate ? 0u : 1u));
  GPIO_SET_OSTATE_F(OFFSET_CAL_SWT_EN, 1u);
  
  if (calibrate)
  {    
    offset_calibration_value = 0;         // reset
    offset_calibration_finished = false;
    offset_calibration_reload = sys_config.adc_zero_offset_samples;
    offset_calibration_cnt = sys_config.adc_zero_offset_samples + sys_config.adc_zero_offset_stabilization;
  }
}


/** Enable DAC2 PA5 with a specific voltage
*/
static void DAC_Config(uint16_t dac_voltage)
{
  DAC_InitTypeDef dac_init = {
    .DAC_Trigger = DAC_Trigger_None,
    .DAC_WaveGeneration = DAC_WaveGeneration_None,
    .DAC_OutputBuffer = DAC_OutputBuffer_Enable
  };

  /* Enable GPIOA clock */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
	GPIO_InitTypeDef gpio = {
  	.GPIO_Pin  = GPIO_Pin_5,
  	.GPIO_Mode = GPIO_Mode_AN, //GPIO_Mode_IN,
  	.GPIO_PuPd = GPIO_PuPd_NOPULL, //GPIO_PuPd_NOPULL
	};
  GPIO_Init(GPIOA, &gpio);

  RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);

  /* DAC Channel2 Init */
  DAC_Init(DAC_Channel_2, &dac_init);
  DAC_Cmd(DAC_Channel_2, ENABLE);

  DAC_SetChannel2Data(DAC_Align_12b_R, dac_voltage);
}


static void ADC_DMA_Config(void)
{
  /*------------------------ DMA1 configuration ------------------------------*/
  /* Enable DMA1 clock */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
  /* DMA1 channel1 configuration */
  DMA_DeInit(DMA1_Channel1);
	DMA_InitTypeDef dma = {
    .DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR,
    .DMA_MemoryBaseAddr     = (uint32_t)&ADC_ConvertedValue,
    .DMA_DIR                = DMA_DIR_PeripheralSRC,
  	.DMA_BufferSize         = DIM_OF_F(ADC_ConvertedValue)*2, // ADC_ConvertedValue ist uint32. Dies ermöglich es zwei ADC zusammen aufzusummieren...     das versteht vielleicht jetzt nicht jeder
  	.DMA_PeripheralInc      = DMA_PeripheralInc_Disable,
  	.DMA_MemoryInc          = DMA_MemoryInc_Enable,
  	.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord,
  	.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord,
  	.DMA_Mode               = DMA_Mode_Circular,
  	.DMA_Priority           = DMA_Priority_High,
  	.DMA_M2M                = DMA_M2M_Disable
	};
  DMA_Init(DMA1_Channel1, &dma);

	// DMA Transfer complete interrupt priority
	NVIC_InitTypeDef dma1_ch1_irq = {
		.NVIC_IRQChannel                   = DMA1_Channel1_IRQn,
    .NVIC_IRQChannelPreemptionPriority = 0,
    .NVIC_IRQChannelSubPriority        = 0,
    .NVIC_IRQChannelCmd                = ENABLE
	};
  NVIC_Init(&dma1_ch1_irq);
	DMA_ITConfig(DMA1_Channel1, DMA_IT_TC, ENABLE);

	/* Enable DMA1 channel1 */
  DMA_Cmd(DMA1_Channel1, ENABLE);

  /*----------------- ADC1 configuration with DMA enabled --------------------*/
  /* Enable the HSI oscillator */
  RCC_HSICmd(ENABLE);

  /* Enable GPIOA clock */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
	GPIO_InitTypeDef gpioA = {
  	.GPIO_Pin  = GPIO_Pin_1 | GPIO_Pin_2,
  	.GPIO_Mode = GPIO_Mode_AN, //GPIO_Mode_IN,
  	.GPIO_PuPd = GPIO_PuPd_NOPULL, //GPIO_PuPd_NOPULL
	};
  GPIO_Init(GPIOA, &gpioA);

  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);
	GPIO_InitTypeDef gpioB = {
  	.GPIO_Pin  = GPIO_Pin_14,
  	.GPIO_Mode = GPIO_Mode_OUT,
        .GPIO_OType = GPIO_OType_PP,
  	.GPIO_PuPd = GPIO_PuPd_NOPULL,
	};
  GPIO_Init(GPIOB, &gpioB);

  
  /* Check that HSI oscillator is ready */
  while(RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);

  /* Enable ADC1 clock */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
  /* ADC1 configuration */
	ADC_InitTypeDef adc = {
  	.ADC_Resolution = ADC_Resolution_12b,
  	.ADC_ScanConvMode = ENABLE,
  	.ADC_ContinuousConvMode = ENABLE,
  	.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None,
  	.ADC_DataAlign = ADC_DataAlign_Right,
  	.ADC_NbrOfConversion = 2 // 2 channels
	};
  ADC_Init(ADC1, &adc);
	MODIFY_REG(ADC1->CR2, ADC_CR2_DELS, ADC_DelayLength_15Cycles);

  /* ADC1 regular channel configuration */
  ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1 /*rank*/, ADC_SampleTime_48Cycles); // pa1 low range
  ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 2 /*rank*/, ADC_SampleTime_48Cycles); // pa2 high range


  /* Enable the request after last transfer for DMA Circular mode */
  ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE);

  /* Enable ADC1 DMA */
  ADC_DMACmd(ADC1, ENABLE);

  /* Enable ADC1 */
  ADC_Cmd(ADC1, ENABLE);

  /* Wait until the ADC1 is ready */
  while(ADC_GetFlagStatus(ADC1, ADC_FLAG_ADONS) == RESET)
  {
  }

  /* Start ADC1 Software Conversion */
  ADC_SoftwareStartConv(ADC1);
}


/**

*/
void adc_sum(void)
{
  static uint16_t avg_pos = 1;
  static uint16_t avg_buffer = 0;

  uint32_t sum = 0;
  bool low_range_overflow = false;
  uint32_t *p = ADC_ConvertedValue;
  for (; p < ADC_ConvertedValue+(DIM_OF_F(ADC_ConvertedValue)); p++)
  {
    // high > low range and high range above noise floor
    low_range_overflow |= (*p > (*p << 16) && (*p >= 24 << 16));
    sum += *p;
  }

  
  if(offset_calibration_cnt > 0)
  {
    // ignore the high range
    if (offset_calibration_cnt <= offset_calibration_reload)
    {
        offset_calibration_value += sum & 0x0000FFFF;
    }
    else
    {
      // throw some measurments avail. They are influenced by the real signal
    }
    
    if(--offset_calibration_cnt == 0)
    {
      offset_calibration_finished = true;
    }
    return;
  }
  
  // high range overflow?
  if(sum > (0xFFF0u << 16))  // müsste >= sein, so macht es nie irgendwas...
  {      
    avg[avg_buffer][avg_pos] = sum;
  }
  else
  {
    //uint32_t channel_high = sum >> 16;     // 0.2  Ohm
    //uint32_t channel_low = sum & 0xFFFF;  // 25.5 Ohm (~ 128 * 0.2Ohm)
    avg[avg_buffer][avg_pos] = low_range_overflow ? (sum & 0xFFFF0000) : (sum & 0x0000FFFF);
  }

  // toggle pin to show/measure sample frequency
  //*(__IO uint32_t*)(&GPIOB->BSRRL) = (avg_pos & 1) ? 1 << 14 : 1 << (14 + 16);
  if(++avg_pos >= DIM_OF_F(avg[0])) 
  {
    avg_pos = 1;
    avg_send = avg_buffer + 1;

    if(++avg_buffer >= DIM_OF_F(avg)) avg_buffer = 0;
  }
}


/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
