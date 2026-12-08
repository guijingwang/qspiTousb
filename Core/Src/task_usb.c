/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    task_usb.c
 * @brief   USB CDC task: send 16 bytes every second
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "task_usb.h"
#include "usbd_cdc_if.h"
#include "usb_device.h"
#include "cmsis_os2.h"

#define LOG_TAG "task.usb"
#include "elog.h"

/* Private define ------------------------------------------------------------*/
#define USB_TX_LEN      16U
#define USB_TX_PERIOD   1000U

/* Private variables ---------------------------------------------------------*/
static uint8_t usb_tx_buf[USB_TX_LEN];
static uint32_t usb_tx_counter;

/* Exported functions --------------------------------------------------------*/
void StartUsbTask(void *argument)
{
  /* USER CODE BEGIN StartUsbTask */
  log_i("USB task started");

  for (;;)
  {
    uint8_t i;
    uint8_t ret;

    /* 填充 16 字节：每秒整体 +16，便于在串口工具里观察变化 */
    for (i = 0U; i < USB_TX_LEN; i++)
    {
      usb_tx_buf[i] = (uint8_t)(usb_tx_counter + i);
    }

    /* 仅在设备已被主机枚举配置后再发送，避免对未打开的端点写数据 */
    if (hUsbDeviceHS.dev_state == USBD_STATE_CONFIGURED)
    {
      ret = CDC_Transmit_HS(usb_tx_buf, USB_TX_LEN);
      if (ret == USBD_OK)
      {
        usb_tx_counter += USB_TX_LEN;
      }
    }
    /* 未枚举完成或主机未打开串口时，下个周期重试 */
    osDelay(USB_TX_PERIOD);
  }
  /* USER CODE END StartUsbTask */
}
