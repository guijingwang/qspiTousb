/**
  ******************************************************************************
  * @file    usbd_cdc_if.h
  * @brief   CDC interface for USB Virtual COM Port (HS)
  ******************************************************************************
  */

#ifndef __USBD_CDC_IF_H
#define __USBD_CDC_IF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_cdc.h"

extern USBD_CDC_ItfTypeDef USBD_Interface_fops_HS;

uint8_t CDC_Transmit_HS(uint8_t *Buf, uint16_t Len);
uint8_t CDC_IsPortOpen_HS(void);

#ifdef __cplusplus
}
#endif

#endif /* __USBD_CDC_IF_H */
