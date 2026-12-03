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

#define LOG_TAG "task.qspi"
#include "elog.h"

/* Private defines -----------------------------------------------------------*/
#define QSPI_CMD       0x12
#define QSPI_ADDR      0xABCD1234
#define QSPI_DATA_SIZE 128
#define QSPI_TIMEOUT   2000
#define QSPI_FLAG_RFNE (1UL << 3)

/* Private variables ---------------------------------------------------------*/
extern osSemaphoreId_t qspi_handshakeHandle;
extern QSPI_HandleTypeDef hqspi;

uint8_t qspi_rx_buffer[QSPI_DATA_SIZE];
uint32_t qspi_timeout_tick;

/* Private function prototypes -----------------------------------------------*/
static void qspi_hexdump(const uint8_t *data, size_t len);
static HAL_StatusTypeDef qspi_transfer(void);

/* Exported functions --------------------------------------------------------*/

void StartQspiTask(void *argument)
{
	/* USER CODE BEGIN StartQspiTask */
	log_i("QSPI task started");

	for (;;) {
		osSemaphoreAcquire(qspi_handshakeHandle, osWaitForever);
		log_i("QSPI handshake detected, starting transfer");

		if (qspi_transfer() == HAL_OK) {
			log_i("QSPI transfer completed successfully");
			qspi_hexdump(qspi_rx_buffer, QSPI_DATA_SIZE);
		} else {
			log_e("QSPI transfer failed");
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

	memset(qspi_rx_buffer, 0, QSPI_DATA_SIZE);

	cmd.Instruction = QSPI_CMD;
	cmd.InstructionMode = QSPI_INSTRUCTION_4_LINES;
	cmd.Address = QSPI_ADDR;
	cmd.AddressSize = QSPI_ADDRESS_32_BITS;
	cmd.AddressMode = QSPI_ADDRESS_4_LINES;
	cmd.AlternateByteMode = QSPI_ALTERNATE_BYTES_NONE;
	cmd.DataMode = QSPI_DATA_4_LINES;
	// cmd.DummyCycles = 2; /* 1 MHz  */
	cmd.DummyCycles = 3; /* 5 MHz  */
    // cmd.DummyCycles = 6; /* 10 MHz  */
	cmd.NbData = QSPI_DATA_SIZE;
	cmd.DdrMode = QSPI_DDR_MODE_DISABLE;
	cmd.DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG_DELAY;
	cmd.SIOOMode = QSPI_SIOO_INST_EVERY_CMD;

	log_d("Sending QSPI command: CMD=0x%02X, ADDR=0x%08X, NbData=%d", QSPI_CMD, QSPI_ADDR, QSPI_DATA_SIZE);

	status = HAL_QSPI_Command(&hqspi, &cmd, QSPI_TIMEOUT);
	if (status != HAL_OK) {
		log_e("HAL_QSPI_Command failed: %ld, ErrorCode=%ld", (long)status, (long)hqspi.ErrorCode);
		return status;
	}
	log_d("QSPI Command sent successfully");

	status = HAL_QSPI_Receive(&hqspi, qspi_rx_buffer, QSPI_TIMEOUT);
	if (status != HAL_OK) {
		log_e("HAL_QSPI_Receive failed: %ld, ErrorCode=%ld", (long)status, (long)hqspi.ErrorCode);
	} else {
		log_d("QSPI data read completed");
	}

	return status;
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
