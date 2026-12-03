/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    task_qspi.h
  * @brief   Header for task_qspi.c module
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef TASK_QSPI_H
#define TASK_QSPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "cmsis_os2.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions prototypes ---------------------------------------------*/
void StartQspiTask(void *argument);

/* External variables --------------------------------------------------------*/
extern osSemaphoreId_t qspi_handshakeHandle;

#ifdef __cplusplus
}
#endif

#endif /* TASK_QSPI_H */
