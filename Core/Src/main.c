/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern volatile uint8_t usbKomut;

/* Tam Adim (4 faz) ve Yarim Adim (8 faz) tablolari: {IN1(PD12), IN2(PD13), IN3(PD14), IN4(PD15)} */
static const uint8_t tamAdimTablo[4][4] = {
  {1, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 1},
  {1, 0, 0, 1}
};

static const uint8_t yarimAdimTablo[8][4] = {
  {1, 0, 0, 0},
  {1, 1, 0, 0},
  {0, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 0},
  {0, 0, 1, 1},
  {0, 0, 0, 1},
  {1, 0, 0, 1}
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */
static void StepPinleriYaz(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void StepPinleriYaz(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4)
{
  if (in1) LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_12);   else LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_12);
  if (in2) LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_13);   else LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_13);
  if (in3) LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_14);   else LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_14);
  if (in4) LL_GPIO_SetOutputPin(GPIOD, LL_GPIO_PIN_15);   else LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_15);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USB_DEVICE_Init();

  /* USER CODE BEGIN 2 */
  uint8_t calisiyor = 0;        /* 0: Dur, 1: Calis */
  uint8_t yon = 1;              /* 1: Ileri, 0: Geri */
  uint8_t mod = 0;              /* 0: Tam Adim, 1: Yarim Adim */
  int8_t adimIndeks = 0;

  uint32_t sonAdimZamani = 0;
  uint32_t adimGecikmesi = 10;  /* ms - motor hizi (5-15 ms arasi ayarlanabilir) */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* 1. LabVIEW'den CN5 USB (Virtual COM Port) uzerinden gelen '1'-'6' komutlari */
    if (usbKomut != 0)
    {
      uint8_t rx = usbKomut;
      usbKomut = 0;

      switch (rx)
      {
        case '1': calisiyor = 1; break;  /* Baslat */
        case '2':                        /* Durdur */
          calisiyor = 0;
          StepPinleriYaz(0, 0, 0, 0);
          break;
        case '3': yon = 1; break;        /* Ileri */
        case '4': yon = 0; break;        /* Geri */
        case '5':                        /* Tam Adim */
          mod = 0;
          adimIndeks %= 4;
          break;
        case '6':                        /* Yarim Adim */
          mod = 1;
          break;
        default:
          break;
      }
    }

    /* 2. Fiziksel GPIOC butonlari (PULL-UP oldugu icin basinca 0 okur) */
    if (LL_GPIO_IsInputPinSet(GPIOC, baslat_Pin) == 0)    { calisiyor = 1; }
    if (LL_GPIO_IsInputPinSet(GPIOC, durdur_Pin) == 0)    { calisiyor = 0; StepPinleriYaz(0, 0, 0, 0); }
    if (LL_GPIO_IsInputPinSet(GPIOC, ileri_Pin) == 0)     { yon = 1; }
    if (LL_GPIO_IsInputPinSet(GPIOC, geri_Pin) == 0)      { yon = 0; }
    if (LL_GPIO_IsInputPinSet(GPIOC, tamAdim_Pin) == 0)   { mod = 0; adimIndeks %= 4; }
    if (LL_GPIO_IsInputPinSet(GPIOC, yarimAdim_Pin) == 0) { mod = 1; }

    /* 3. Step motoru IN1-IN4 (PD12-PD15) uzerinden sur */
    if (calisiyor && (HAL_GetTick() - sonAdimZamani >= adimGecikmesi))
    {
      sonAdimZamani = HAL_GetTick();

      if (mod == 0) /* Tam Adim */
      {
        StepPinleriYaz(tamAdimTablo[adimIndeks][0],
                       tamAdimTablo[adimIndeks][1],
                       tamAdimTablo[adimIndeks][2],
                       tamAdimTablo[adimIndeks][3]);

        adimIndeks = yon ? (adimIndeks + 1) % 4 : (adimIndeks + 3) % 4;
      }
      else /* Yarim Adim */
      {
        StepPinleriYaz(yarimAdimTablo[adimIndeks][0],
                       yarimAdimTablo[adimIndeks][1],
                       yarimAdimTablo[adimIndeks][2],
                       yarimAdimTablo[adimIndeks][3]);

        adimIndeks = yon ? (adimIndeks + 1) % 8 : (adimIndeks + 7) % 8;
      }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_5);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_5)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  LL_RCC_HSE_Enable();

  /* Wait till HSE is ready */
  while(LL_RCC_HSE_IsReady() != 1)
  {
  }
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_8, 336, LL_RCC_PLLP_DIV_2);
  LL_RCC_PLL_ConfigDomain_48M(LL_RCC_PLLSOURCE_HSE, LL_RCC_PLLM_DIV_8, 336, LL_RCC_PLLQ_DIV_7);
  LL_RCC_PLL_Enable();

  /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {
  }
  while (LL_PWR_IsActiveFlag_VOS() == 0)
  {
  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_4);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_2);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

  /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {
  }
  LL_SetSystemCoreClock(168000000);

  /* Update the time base */
  if (HAL_InitTick (TICK_INT_PRIORITY) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
void MX_GPIO_Init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOH);
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOD);

  /**/
  LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_12|LL_GPIO_PIN_13|LL_GPIO_PIN_14|LL_GPIO_PIN_15);

  /**/
  GPIO_InitStruct.Pin = baslat_Pin|durdur_Pin|ileri_Pin|geri_Pin
                          |tamAdim_Pin|yarimAdim_Pin;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
  LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /**/
  GPIO_InitStruct.Pin = LL_GPIO_PIN_12|LL_GPIO_PIN_13|LL_GPIO_PIN_14|LL_GPIO_PIN_15;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  LL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
