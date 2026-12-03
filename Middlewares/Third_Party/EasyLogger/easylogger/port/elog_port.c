#include <elog.h>
#include <stdio.h>
#include "cmsis_os2.h"
#include "usart.h"

extern osSemaphoreId_t elog_lockHandle;
extern osSemaphoreId_t elog_asyncHandle;

ElogErrCode elog_port_init(void) {
    ElogErrCode result = ELOG_NO_ERR;
    return result;
}

void elog_port_deinit(void) {
}

void elog_port_output(const char *log, size_t size) {
    HAL_UART_Transmit(&huart2, (uint8_t *)log, size, HAL_MAX_DELAY);
}

void elog_port_output_lock(void) {
    osSemaphoreAcquire(elog_lockHandle, osWaitForever);
}

void elog_port_output_unlock(void) {
    osSemaphoreRelease(elog_lockHandle);
}

const char *elog_port_get_time(void) {
    static char cur_system_time[16] = "";
    snprintf(cur_system_time, 16, "%lu", osKernelGetTickCount());
    return cur_system_time;
}

const char *elog_port_get_p_info(void) {
    return "";
}

const char *elog_port_get_t_info(void) {
    return "";
}

void elog_async_output_notice(void) {
    osSemaphoreRelease(elog_asyncHandle);
}

void elog_entry(void *para) {
    size_t get_log_size = 0;
#ifdef ELOG_ASYNC_LINE_OUTPUT
    static char poll_get_buf[ELOG_LINE_BUF_SIZE - 4];
#else
    static char poll_get_buf[ELOG_ASYNC_OUTPUT_BUF_SIZE - 4];
#endif

    for(;;) {
        osSemaphoreAcquire(elog_asyncHandle, osWaitForever);
        while (1) {
#ifdef ELOG_ASYNC_LINE_OUTPUT
            get_log_size = elog_async_get_line_log(poll_get_buf, sizeof(poll_get_buf));
#else
            get_log_size = elog_async_get_log(poll_get_buf, sizeof(poll_get_buf));
#endif
            if (get_log_size) {
                elog_port_output(poll_get_buf, get_log_size);
            } else {
                break;
            }
        }
    }
}
