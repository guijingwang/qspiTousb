/**
  ******************************************************************************
  * @file    task_usb.h
  * @brief   Header for task_usb.c module
  ******************************************************************************
  */

#ifndef TASK_USB_H
#define TASK_USB_H

#ifdef __cplusplus
extern "C" {
#endif

#include "cmsis_os2.h"

/* Exported functions prototypes ---------------------------------------------*/
void StartUsbTask(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* TASK_USB_H */
