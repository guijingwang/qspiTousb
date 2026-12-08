/**
  ******************************************************************************
  * @file    usb_device.c
  * @brief   USB Device (CDC) initialization
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_cdc.h"
#include "usbd_cdc_if.h"
#include "elog.h"

/* Private variables ---------------------------------------------------------*/
USBD_HandleTypeDef hUsbDeviceHS;

/* Exported functions --------------------------------------------------------*/
void MX_USB_DEVICE_Init(void)
{
  HAL_PWREx_EnableUSBVoltageDetector();

  if (USBD_Init(&hUsbDeviceHS, &VCP_Desc, 0) != USBD_OK)
  {
    log_e("USBD_Init failed");
    Error_Handler();
  }

  if (USBD_RegisterClass(&hUsbDeviceHS, USBD_CDC_CLASS) != USBD_OK)
  {
    Error_Handler();
  }

  if (USBD_CDC_RegisterInterface(&hUsbDeviceHS, &USBD_Interface_fops_HS) != USBD_OK)
  {
    Error_Handler();
  }

  if (USBD_Start(&hUsbDeviceHS) != USBD_OK)
  {
    Error_Handler();
  }

  log_i("USB CDC HS initialized");
}
