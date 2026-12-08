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
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "quadspi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "usb_device.h"

#define LOG_TAG "main"

#include <stdio.h>
#include "elog.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_QUADSPI_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  printf("\r\n\r\n");
  elog_init();
  /* 只保留级别前缀，输出形如 "I/ xxx" */
  elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_LVL);
  elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_LVL);
  elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_LVL);
  elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_LVL);
  elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_LVL);
  elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_LVL);
#ifdef ELOG_COLOR_ENABLE
  /* 关闭 ANSI 颜色，避免串口工具里出现乱码转义字符 */
  elog_set_text_color_enabled(false);
#endif
  elog_start();

  log_i("====== ** dbgtool_h750_cubemx ** ======");
  log_i("Build: %s ***  %s ", __DATE__, __TIME__);

  /* PLL3 = 48 MHz for USB HS kernel clock (HSE 24MHz / 24 × 336 / 7 = 48MHz).
     Bypasses HAL because HAL_RCCEx_PeriphCLKConfig silently misconfigures DIVM3
     and the USB kernel clock source register is D2CCIP2R (not D2CCIP1R). */
  MX_PLL3_USB48_Init();

  /* 初始化 USB 高速 CDC 设备 */
  MX_USB_DEVICE_Init();
  log_i("USB CDC device initialized");

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 2;
  RCC_OscInitStruct.PLL.PLLN = 80;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enable I/O Compensation Cell (required for high-speed I/O like ULPI USB, 480 Mbps).
      Official STM32H7 CDC_Standalone example does this. */
  __HAL_RCC_CSI_ENABLE();
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  HAL_EnableCompensationCell();

  HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
}

/* USER CODE BEGIN 4 */

/**
  * @brief  Configure PLL3 to produce 48 MHz USB HS kernel clock.
  *
  *         Formula:  HSE 24 MHz / DIVM3(24) × N3(336) / DIVQ3(7) = 48 MHz
  *
  *         Bypasses HAL_RCCEx_PeriphCLKConfig because:
  *         1. The HAL macro __HAL_RCC_PLL3_CONFIG silently sets DIVM3=8 (field
  *            collision with other PLLs in the shared PLLCKSELR register).
  *         2. USB kernel clock source lives in D2CCIP2R bits 20-21 (USBSEL),
  *            not D2CCIP1R.
  */
void MX_PLL3_USB48_Init(void)
{
  /* 1. Disable PLL3 if running */
  CLEAR_BIT(RCC->CR, RCC_CR_PLL3ON);
  {
    uint32_t tick = HAL_GetTick();
    while ((READ_BIT(RCC->CR, RCC_CR_PLL3RDY) != 0U))
    {
      if ((HAL_GetTick() - tick) > 50U) { break; }
    }
  }

  /* 2. DIVM3 = 24  (PLLCKSELR bits 20-23) */
  RCC->PLLCKSELR = (RCC->PLLCKSELR & ~(0xFUL << 20)) | (24UL << 20);

  /* 3. PLL3DIVR: N=336, P=2, Q=7, R=2  (hardware stores value - 1) */
  RCC->PLL3DIVR =
      ((336UL - 1UL) & 0x1FFUL) |
      (((2UL - 1UL) << 9UL)  & (0x7FUL << 9UL)) |
      (((7UL - 1UL) << 16UL) & (0x7FUL << 16UL)) |
      (((2UL - 1UL) << 24UL) & (0x7FUL << 24UL));

  /* 4. PLL3FRACR = 0 */
  RCC->PLL3FRACR = 0;

  /* 5. VCOSEL = WIDE (192-836 MHz), RGE = 0 (1-2 MHz input), enable DIVQ3+DIVR3 */
  {
    uint32_t val = RCC->PLLCFGR;
    val &= ~(0x3UL << 9);                        /* clear VCOSEL + RGE */
    val |=  (0x1UL << 9);                        /* VCOSEL = WIDE */
    val &= ~(0x3UL << 10);                       /* RGE = 0 */
    val |=  (0x1UL << 23) | (0x1UL << 24);       /* DIVQ3EN + DIVR3EN */
    RCC->PLLCFGR = val;
  }

  /* 6. Enable PLL3 and wait for lock */
  SET_BIT(RCC->CR, RCC_CR_PLL3ON);
  {
    uint32_t tick = HAL_GetTick();
    while (READ_BIT(RCC->CR, RCC_CR_PLL3RDY) == 0U)
    {
      if ((HAL_GetTick() - tick) > 200U) { Error_Handler(); }
    }
  }

  /* 7. USB kernel clock = PLL3Q  (D2CCIP2R bits 20-21: 10 = PLL3) */
  RCC->D2CCIP2R = (RCC->D2CCIP2R & ~(0x3UL << 20)) | (0x2UL << 20);
}

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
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
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
