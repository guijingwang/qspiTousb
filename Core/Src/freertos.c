/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#define LOG_TAG "APP_FREERTOS"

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
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* Definitions for elogTask */
osThreadId_t elogTaskHandle;
const osThreadAttr_t elogTask_attributes = {
        .name = "elogTask",
        .stack_size = 256 * 4,
        .priority = (osPriority_t)osPriorityRealtime,
};

/* Definitions for qspiTask */
osThreadId_t qspiTaskHandle;
const osThreadAttr_t qspiTask_attributes = {
        .name = "qspiTask",
        .stack_size = 512 * 4,
        .priority = (osPriority_t)osPriorityRealtime,
};

/* Definitions for usbTask */
osThreadId_t usbTaskHandle;
const osThreadAttr_t usbTask_attributes = {
        .name = "usbTask",
        .stack_size = 512 * 4,
        .priority = (osPriority_t)osPriorityNormal,
};

/* Definitions for elog_lock */
osSemaphoreId_t elog_lockHandle;
const osSemaphoreAttr_t elog_lock_attributes = {.name = "elog_lock"};

/* Definitions for elog_async */
osSemaphoreId_t elog_asyncHandle;
const osSemaphoreAttr_t elog_async_attributes = {.name = "elog_async"};

/* Definitions for qspi_handshake */
osSemaphoreId_t qspi_handshakeHandle;
const osSemaphoreAttr_t qspi_handshake_attributes = {.name = "qspi_handshake"};

/* Definitions for qspi_rx_ready  (qspiTask -> usbTask: 50KB 已就绪) */
osSemaphoreId_t qspi_rx_readyHandle;
const osSemaphoreAttr_t qspi_rx_ready_attributes = {.name = "qspi_rx_ready"};

/* Definitions for usb_tx_done    (USB ISR   -> usbTask: 上一片发完，可发下一片) */
osSemaphoreId_t usb_tx_doneHandle;
const osSemaphoreAttr_t usb_tx_done_attributes = {.name = "usb_tx_done"};

/* Definitions for qspi_buf_free  (usbTask   -> qspiTask: 50KB 已全部发出，可覆盖) */
osSemaphoreId_t qspi_buf_freeHandle;
const osSemaphoreAttr_t qspi_buf_free_attributes = {.name = "qspi_buf_free"};

extern void elog_entry(void *argument);
void StartQspiTask(void *argument);
void StartUsbTask(void *argument);

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
	elog_lockHandle = osSemaphoreNew(1, 1, &elog_lock_attributes);
	elog_asyncHandle = osSemaphoreNew(1, 0, &elog_async_attributes);
	qspi_handshakeHandle = osSemaphoreNew(1, 0, &qspi_handshake_attributes);
	qspi_rx_readyHandle = osSemaphoreNew(1, 0, &qspi_rx_ready_attributes);
	usb_tx_doneHandle = osSemaphoreNew(1, 0, &usb_tx_done_attributes);
	qspi_buf_freeHandle = osSemaphoreNew(1, 1, &qspi_buf_free_attributes);  /* 初始 1：buffer 一开始是空的可写 */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
	elogTaskHandle = osThreadNew(elog_entry, NULL, &elogTask_attributes);

  qspiTaskHandle = osThreadNew(StartQspiTask, NULL, &qspiTask_attributes);

  usbTaskHandle = osThreadNew(StartUsbTask, NULL, &usbTask_attributes);

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */

	log_i("defaultTask started");
	/* Infinite loop */
	for (;;) {
		log_v("led on");
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);   // led on
		osDelay(1000);

		log_v("led off");
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);   // led off
		osDelay(200);
	}
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

