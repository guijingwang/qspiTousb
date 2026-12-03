/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    retarget_io.c
  * @brief   This file provides the implementation of printf/scanf redirection
  *          to UART2 for different compiler versions
  ******************************************************************************
  * @attention
  *
  * This file supports multiple compiler versions:
  * - ARM Compiler (ARMCC) v5 (AC5)
  * - ARM Compiler v6 (AC6 / ARMCLANG)
  * - GCC
  * - IAR Embedded Workbench
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "usart.h"
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/**
  * @brief  Retarget printf to UART2
  * @param  ch: Character to send
  * @retval Character sent
  */
int __io_putchar(int ch)
{
  uint8_t c = (uint8_t)ch;
  HAL_UART_Transmit(&huart2, &c, 1, 1000);
  return ch;
}

/**
  * @brief  Retarget scanf from UART2
  * @param  None
  * @retval Character received
  */
int __io_getchar(void)
{
  uint8_t c = 0;
  HAL_UART_Receive(&huart2, &c, 1, 1000);
  return (int)c;
}

/* ===========================================================================
   Support for ARM Compiler v5 (AC5)
   =========================================================================== */
#if defined(__CC_ARM) && !defined(__ARMCC_VERSION)
/* Old-style check for AC5 */
#define _AC5_COMPILER 1
#endif

#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION < 6000000)
/* Newer check for AC5 */
#define _AC5_COMPILER 1
#endif

#ifdef _AC5_COMPILER

/**
  * @brief  Low level output for ARM Compiler v5 (AC5)
  * @param  ch: Character to send
  * @param  f: File pointer
  * @retval Character sent
  */
int fputc(int ch, FILE *f)
{
  (void)f;
  return __io_putchar(ch);
}

/**
  * @brief  Low level input for ARM Compiler v5 (AC5)
  * @param  f: File pointer
  * @retval Character received
  */
int fgetc(FILE *f)
{
  (void)f;
  return __io_getchar();
}

/**
  * @brief  Ferror function for ARM Compiler v5 (AC5)
  * @param  f: File pointer
  * @retval Error status
  */
int ferror(FILE *f)
{
  (void)f;
  return EOF;
}

#endif /* _AC5_COMPILER */

/* ===========================================================================
   Support for ARM Compiler v6 (AC6 / ARMCLANG)
   =========================================================================== */
#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6000000)

/**
  * @brief  Low level output for ARM Compiler v6 (AC6)
  * @param  ch: Character to send
  * @param  f: File pointer
  * @retval Character sent
  */
int fputc(int ch, FILE *f)
{
  (void)f;
  return __io_putchar(ch);
}

/**
  * @brief  Low level input for ARM Compiler v6 (AC6)
  * @param  f: File pointer
  * @retval Character received
  */
int fgetc(FILE *f)
{
  (void)f;
  return __io_getchar();
}

#endif /* ARM Compiler v6 */

/* ===========================================================================
   Support for GCC
   =========================================================================== */
#if defined(__GNUC__) && !defined(__ARMCC_VERSION)

/**
  * @brief  Low level output for GCC (via _write)
  * @param  file: File descriptor
  * @param  ptr: Pointer to data
  * @param  len: Length of data
  * @retval Number of bytes written
  */
int _write(int file, char *ptr, int len)
{
  (void)file;
  int i = 0;
  for (i = 0; i < len; i++)
  {
    __io_putchar((unsigned char)*ptr++);
  }
  return len;
}

/**
  * @brief  Low level input for GCC (via _read)
  * @param  file: File descriptor
  * @param  ptr: Pointer to data
  * @param  len: Length of data
  * @retval Number of bytes read
  */
int _read(int file, char *ptr, int len)
{
  (void)file;
  int i = 0;
  for (i = 0; i < len; i++)
  {
    *ptr++ = __io_getchar();
  }
  return len;
}

#endif /* GCC */

/* ===========================================================================
   Support for IAR Embedded Workbench
   =========================================================================== */
#if defined(__ICCARM__)

#include <yfuns.h>

/**
  * @brief  Low level output for IAR
  * @param  handle: File handle
  * @param  buf: Pointer to data
  * @param  bufsize: Buffer size
  * @retval Number of bytes written
  */
size_t __write(int handle, const unsigned char *buf, size_t bufsize)
{
  if (handle != _LLIO_STDOUT)
  {
    return 0;
  }

  for (size_t i = 0; i < bufsize; i++)
  {
    __io_putchar(buf[i]);
  }
  return bufsize;
}

/**
  * @brief  Low level input for IAR
  * @param  handle: File handle
  * @param  buf: Pointer to data
  * @param  bufsize: Buffer size
  * @retval Number of bytes read
  */
size_t __read(int handle, unsigned char *buf, size_t bufsize)
{
  if (handle != _LLIO_STDIN)
  {
    return 0;
  }

  for (size_t i = 0; i < bufsize; i++)
  {
    buf[i] = __io_getchar();
  }
  return bufsize;
}

#endif /* IAR Embedded Workbench */

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
