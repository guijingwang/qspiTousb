/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    task_usb.c
 * @brief   USB CDC task: forward QSPI RX buffer to host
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

/* Private defines -----------------------------------------------------------*/
/* 必须与 task_qspi.c 里的 QSPI_DATA_SIZE 保持一致 */
#define QSPI_DATA_SIZE (1024U * 50U)

/* HS bulk 端点最大包 512 字节，CDC_Transmit_HS 的 Len 是 uint16_t */
#define USB_CDC_MTU        512U

/* Private variables ---------------------------------------------------------*/
extern osSemaphoreId_t qspi_rx_readyHandle;
extern osSemaphoreId_t qspi_buf_freeHandle;
extern osSemaphoreId_t usb_tx_doneHandle;

extern uint32_t qspi_rx_buffer[];

/* Private function prototypes -----------------------------------------------*/
static HAL_StatusTypeDef usb_transmit_all(const uint8_t *src, uint32_t len);

/* Exported functions --------------------------------------------------------*/
void StartUsbTask(void *argument)
{
  /* USER CODE BEGIN StartUsbTask */
  log_i("USB task started");

  for (;;)
  {
    uint8_t ret;

    /* 等待 qspiTask 完成一次 50KB 采样 */
    osSemaphoreAcquire(qspi_rx_readyHandle, osWaitForever);

    if (hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED)
    {
      log_w("USB not configured yet, skipping this QSPI snapshot");
      goto release_buf;
    }

    ret = usb_transmit_all((const uint8_t *)qspi_rx_buffer, QSPI_DATA_SIZE);
    if (ret != HAL_OK)
    {
      log_e("USB CDC forward failed at offset %lu", (unsigned long)ret);
    }
    else
    {
      log_i("USB CDC forwarded %u bytes OK", QSPI_DATA_SIZE);
    }

release_buf:
    /* 通知 qspiTask：buffer 已发出（或已放弃），可以覆写下一笔 */
    osSemaphoreRelease(qspi_buf_freeHandle);
  }
  /* USER CODE END StartUsbTask */
}

/* Private functions ---------------------------------------------------------*/

/**
 * 把任意长度的缓冲区通过 USB CDC 逐片发出。
 * 每片 MTU 字节；每发完一片等待 USB ISR 回调 release 下一片。
 * 遇到 USBD_BUSY 做短暂重试；其他错误返回当前已发字节偏移。
 */
static HAL_StatusTypeDef usb_transmit_all(const uint8_t *src, uint32_t len)
{
  uint32_t sent = 0U;

  while (sent < len)
  {
    uint32_t chunk = (len - sent > USB_CDC_MTU) ? USB_CDC_MTU : (len - sent);
    uint8_t  ret;
    uint32_t retry = 0U;

    do
    {
      ret = CDC_Transmit_HS((uint8_t *)(src + sent), (uint16_t)chunk);
      if (ret == USBD_BUSY)
      {
        /* 主机可能短暂阻塞；小睡一下等前一笔完成 */
        osDelay(1);
        retry++;
      }
    } while (ret == USBD_BUSY && retry < 1000U);

    if (ret != USBD_OK)
    {
      log_e("CDC_Transmit_HS failed: ret=%u at offset %lu",
            (unsigned)ret, (unsigned long)sent);
      return (HAL_StatusTypeDef)sent;
    }

    /* 等待 USB ISR 回调：当前片已发完 */
    if (osSemaphoreAcquire(usb_tx_doneHandle, 1000U) != osOK)
    {
      log_e("usb_tx_done timeout at offset %lu", (unsigned long)sent);
      return (HAL_StatusTypeDef)sent;
    }

    sent += chunk;
  }

  return HAL_OK;
}
