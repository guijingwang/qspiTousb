/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    task_qspi.c
 * @brief   QSPI Master task implementation
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "task_qspi.h"
#include "quadspi.h"
#include "cmsis_os2.h"
#include "string.h"
#include "stdio.h"
#include "stm32h7xx_hal_qspi.h"

#define LOG_TAG "task.qspi"
#include "elog.h"

/* Private defines -----------------------------------------------------------*/
#define QSPI_DATA_SIZE (1024*50)
#define QSPI_TIMEOUT   2000
#define QSPI_FLAG_RFNE (1UL << 3)

/* Private variables ---------------------------------------------------------*/
extern osSemaphoreId_t qspi_handshakeHandle;
extern osSemaphoreId_t qspi_rx_readyHandle;
extern osSemaphoreId_t qspi_buf_freeHandle;
extern QSPI_HandleTypeDef hqspi;

uint32_t qspi_rx_buffer[QSPI_DATA_SIZE / 4];
uint32_t qspi_timeout_tick;

/* Private function prototypes -----------------------------------------------*/
static void qspi_hexdump(const uint8_t *data, size_t len);
static int qspi_verify_ramp(const uint8_t *data, size_t len);
static HAL_StatusTypeDef qspi_receive_words(uint32_t *buf, uint32_t bytes);
static HAL_StatusTypeDef qspi_transfer(void);

/* Exported functions --------------------------------------------------------*/
unsigned int qspi_transfer_pass_count = 0;
unsigned int qspi_transfer_fail_count = 0;
void StartQspiTask(void *argument)
{
	/* USER CODE BEGIN StartQspiTask */
	log_i("QSPI task started");

	for (;;) {
		osSemaphoreAcquire(qspi_handshakeHandle, osWaitForever);
		log_i("******QSPI handshake detected, starting transfer ********\r\n");

		/* Wait for the slave FIFO to be filled. */
//		osDelay(1);

		if (qspi_transfer() == HAL_OK) {
			// log_i("QSPI transfer completed successfully");

			if (qspi_verify_ramp((const uint8_t *)qspi_rx_buffer, QSPI_DATA_SIZE) == 0) {
				// log_i("QSPI data check passed");
				qspi_transfer_pass_count++;
			} else {
				// log_i("QSPI data check failed");
				qspi_transfer_fail_count++;
			}
			log_i("QSPI transfer pass count: %d, fail count: %d", qspi_transfer_pass_count, qspi_transfer_fail_count);

			/* 通知 usbTask：50KB 已就绪，可以开始发 */
			osSemaphoreRelease(qspi_rx_readyHandle);

			/* 阻塞直到 usbTask 把整块 buffer 通过 USB 发完，避免被下一次传输覆盖 */
			osSemaphoreAcquire(qspi_buf_freeHandle, osWaitForever);
		} else {
			log_e("QSPI transfer failed");
			/* 失败也要让出 buffer，防止 usbTask 永远等不到 ready */
			osSemaphoreRelease(qspi_buf_freeHandle);
		}
	}
	/* USER CODE END StartQspiTask */
}

/* Private functions ---------------------------------------------------------*/

static HAL_StatusTypeDef qspi_transfer(void)
{
	QSPI_CommandTypeDef cmd = {0};
	HAL_StatusTypeDef status;

	log_d("QSPI state before transfer: %ld", (long)hqspi.State);

	memset(qspi_rx_buffer, 0, sizeof(qspi_rx_buffer));

	/* 从机为纯数据发送模式：无指令、无地址，仅 4 线数据阶段 */
	cmd.InstructionMode = QSPI_INSTRUCTION_NONE;
	cmd.AddressMode = QSPI_ADDRESS_NONE;
	cmd.AlternateByteMode = QSPI_ALTERNATE_BYTES_NONE;
	cmd.DataMode = QSPI_DATA_4_LINES;
	/*
	 * STM32H7 勘误：间接读只有 data 阶段时 QUADSPI 会挂死（BUSY 不清零）。
	 * 规避方法：至少插入 2 个 dummy cycles。
	 */
	cmd.DummyCycles = 2;
	cmd.NbData = QSPI_DATA_SIZE;
	cmd.DdrMode = QSPI_DDR_MODE_DISABLE;
	cmd.DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG_DELAY;
	cmd.SIOOMode = QSPI_SIOO_INST_EVERY_CMD;

	// log_d("QSPI data-only read: %d bytes, 4 lines, 2 dummy cycles", QSPI_DATA_SIZE);

	status = HAL_QSPI_Command(&hqspi, &cmd, QSPI_TIMEOUT);
	if (status != HAL_OK) {
		log_e("HAL_QSPI_Command failed: %ld, ErrorCode=%ld", (long)status, (long)hqspi.ErrorCode);
		HAL_QSPI_Abort(&hqspi);
		return status;
	}
	// log_d("QSPI Command sent successfully");

	status = qspi_receive_words(qspi_rx_buffer, QSPI_DATA_SIZE);
	if (status != HAL_OK) {
		log_e("QSPI receive failed: %ld, ErrorCode=%ld", (long)status, (long)hqspi.ErrorCode);
		/* 超时后 QUADSPI 的 BUSY 位可能仍为 1，必须 Abort 才能继续下一次传输 */
		HAL_QSPI_Abort(&hqspi);
	} else {
		// log_d("QSPI data read completed");
	}

	return status;
}

/*
 * 用 32 位方式读取 QUADSPI FIFO，而不是 HAL 的逐字节读取。
 * 逐字节轮询在 5 MHz 下吞吐不足，FIFO 容易溢出/取到错位数据。
 */
static HAL_StatusTypeDef qspi_receive_words(uint32_t *buf, uint32_t bytes)
{
	uint32_t addr_reg = READ_REG(hqspi.Instance->AR);
	uint32_t words = bytes / 4U;
	uint32_t tickstart = HAL_GetTick();
	uint32_t i;

	if ((bytes % 4U) != 0U) {
		return HAL_ERROR;
	}

	hqspi.State = HAL_QSPI_STATE_BUSY_INDIRECT_RX;

	__HAL_QSPI_CLEAR_FLAG(&hqspi, QSPI_FLAG_TC);

	/* FMODE = 01：indirect read（HAL 的 QSPI_FUNCTIONAL_MODE_* 只在 hal_qspi.c 内部定义） */
	MODIFY_REG(hqspi.Instance->CCR, QUADSPI_CCR_FMODE, QUADSPI_CCR_FMODE_0);
	WRITE_REG(hqspi.Instance->AR, addr_reg);

	for (i = 0U; i < words; i++) {
		while ((READ_REG(hqspi.Instance->SR) & (QSPI_FLAG_FT | QSPI_FLAG_TC)) == 0U) {
			if ((HAL_GetTick() - tickstart) > QSPI_TIMEOUT) {
				hqspi.ErrorCode |= HAL_QSPI_ERROR_TIMEOUT;
				return HAL_TIMEOUT;
			}
		}
		buf[i] = READ_REG(hqspi.Instance->DR);
	}

	while ((READ_REG(hqspi.Instance->SR) & QSPI_FLAG_TC) == 0U) {
		if ((HAL_GetTick() - tickstart) > QSPI_TIMEOUT) {
			hqspi.ErrorCode |= HAL_QSPI_ERROR_TIMEOUT;
			return HAL_TIMEOUT;
		}
	}

	__HAL_QSPI_CLEAR_FLAG(&hqspi, QSPI_FLAG_TC);
	hqspi.State = HAL_QSPI_STATE_READY;

	return HAL_OK;
}

/*
 * 校验从机发送的循环递增序列：tx_buffer[i] = (uint8_t)(i + 1)。
 * 由于 dummy cycles 会让起始字节相位不固定，这里以首字节为基准，
 * 检查后续是否严格逐字节 +1（含 0xFF -> 0x00 回绕）。
 * 返回 0 表示校验通过；-1 表示失败，并打印首个不匹配位置。
 */
static int qspi_verify_ramp(const uint8_t *data, size_t len)
{
	size_t i;

	if (len == 0U) {
		return -1;
	}

	for (i = 1U; i < len; i++) {
		uint8_t expect = (uint8_t)(data[0] + i);

		if (data[i] != expect) {
			log_e("QSPI data check failed at offset %u: got 0x%02X, expect 0x%02X",
			      (unsigned int)i, data[i], expect);
			return -1;
		}
	}

	return 0;
}

static void qspi_hexdump(const uint8_t *data, size_t len)
{
	size_t i, j;
	char hex_buf[64];
	char ascii_buf[17];

	log_i("QSPI received %u bytes:", len);

	for (i = 0; i < len; i += 16) {
		memset(ascii_buf, ' ', 16);
		ascii_buf[16] = '\0';

		for (j = 0; j < 16 && (i + j) < len; j++) {
			uint8_t byte = data[i + j];
			sprintf(&hex_buf[j * 3], "%02X ", byte);

			if (byte >= 0x20 && byte < 0x7F) {
				ascii_buf[j] = byte;
			} else {
				ascii_buf[j] = '.';
			}
		}

		hex_buf[j * 3] = '\0';
		log_i("%04X: %-48s | %s", (unsigned int)i, hex_buf, ascii_buf);
		// osDelay(1);
	}
}
