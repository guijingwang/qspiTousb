/**
  ******************************************************************************
  * @file    usbd_cdc_if.c
  * @brief   CDC interface implementation for USB Virtual COM Port (HS)
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "usbd_cdc_if.h"
#include "usbd_conf.h"
#include "usb_device.h"
#include "cmsis_os2.h"

/* Private define ------------------------------------------------------------*/
#define APP_RX_DATA_SIZE   256U
#define APP_TX_DATA_SIZE   256U

/* Private variables ---------------------------------------------------------*/
static uint8_t UserRxBufferHS[APP_RX_DATA_SIZE];
static uint8_t UserTxBufferHS[APP_TX_DATA_SIZE];

/* 上位机通过 SET_CONTROL_LINE_STATE 的 DTR 位指示串口打开/关闭 */
static volatile uint8_t cdc_port_open;

/* Externed for USB ISR -> usbTask handshake */
extern osSemaphoreId_t usb_tx_doneHandle;

static int8_t CDC_Init_HS(void);
static int8_t CDC_DeInit_HS(void);
static int8_t CDC_Control_HS(uint8_t cmd, uint8_t *pbuf, uint16_t length);
static int8_t CDC_Receive_HS(uint8_t *pbuf, uint32_t *Len);
static int8_t CDC_TransmitCplt_HS(uint8_t *pbuf, uint32_t *Len, uint8_t epnum);

USBD_CDC_ItfTypeDef USBD_Interface_fops_HS = {
  CDC_Init_HS,
  CDC_DeInit_HS,
  CDC_Control_HS,
  CDC_Receive_HS,
  CDC_TransmitCplt_HS
};

/* Private functions ---------------------------------------------------------*/
static int8_t CDC_Init_HS(void)
{
  cdc_port_open = 0U;
  USBD_CDC_SetTxBuffer(&hUsbDeviceHS, UserTxBufferHS, 0U);
  USBD_CDC_SetRxBuffer(&hUsbDeviceHS, UserRxBufferHS);
  return USBD_OK;
}

static int8_t CDC_DeInit_HS(void)
{
  cdc_port_open = 0U;
  return USBD_OK;
}

static int8_t CDC_Control_HS(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
  UNUSED(length);

  switch (cmd)
  {
    case CDC_SET_CONTROL_LINE_STATE:
    {
      /* wLength=0 时 ST CDC 库把 SETUP 请求结构体作为 pbuf 传入。
         wValue bit0 = DTR：1=上位机打开串口，0=关闭串口。 */
      USBD_SetupReqTypedef *req = (USBD_SetupReqTypedef *)pbuf;
      cdc_port_open = ((req->wValue & 0x01U) != 0U) ? 1U : 0U;
      break;
    }

    case CDC_SET_LINE_CODING:
    case CDC_GET_LINE_CODING:
    default:
      /* 仅发送场景，其他控制请求直接接受 */
      break;
  }
  return USBD_OK;
}

static int8_t CDC_Receive_HS(uint8_t *pbuf, uint32_t *Len)
{
  UNUSED(Len);
  /* 未使用接收方向，重新挂接缓冲区即可 */
  USBD_CDC_SetRxBuffer(&hUsbDeviceHS, pbuf);
  USBD_CDC_ReceivePacket(&hUsbDeviceHS);
  return USBD_OK;
}

static int8_t CDC_TransmitCplt_HS(uint8_t *pbuf, uint32_t *Len, uint8_t epnum)
{
  UNUSED(pbuf);
  UNUSED(Len);
  UNUSED(epnum);
  /* 通知 usbTask：当前这一片已发完，可发下一片 */
  if (usb_tx_doneHandle != NULL) {
    osSemaphoreRelease(usb_tx_doneHandle);
  }
  return USBD_OK;
}

/* Exported functions --------------------------------------------------------*/
uint8_t CDC_IsPortOpen_HS(void)
{
  return cdc_port_open;
}

uint8_t CDC_Transmit_HS(uint8_t *Buf, uint16_t Len)
{
  USBD_CDC_HandleTypeDef *hcdc =
      (USBD_CDC_HandleTypeDef *)hUsbDeviceHS.pClassData;

  if (hcdc == NULL)
  {
    return USBD_FAIL;
  }

  if (hcdc->TxState != 0U)
  {
    /* 上一次发送尚未完成（或主机未打开端口） */
    return USBD_BUSY;
  }

  USBD_CDC_SetTxBuffer(&hUsbDeviceHS, Buf, Len);
  return USBD_CDC_TransmitPacket(&hUsbDeviceHS);
}
