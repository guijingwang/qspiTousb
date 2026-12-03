/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    retarget_io.h
  * @brief   This file contains the function prototypes for retarget_io.c
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __RETARGET_IO_H__
#define __RETARGET_IO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdio.h>

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/**
  * @brief  Low level output for printf redirection to UART
  * @param  ch: Character to send
  * @retval Character sent
  */
int __io_putchar(int ch);

/**
  * @brief  Low level input for scanf redirection from UART
  * @param  None
  * @retval Character received
  */
int __io_getchar(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __RETARGET_IO_H__ */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
