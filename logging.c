#include "f_util.h"
#include "ff.h"
#include <stdint.h>
#include <pico/time.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "hw_config.h"
#include "logging.h"
#include <string.h>
#include "hardware/gpio.h"

#define SD_POWER_DETECT_PIN 10 // TODO: Change this pin number to something real
#define FILENAME "data_log.csv"

static FATFS fs;
static FIL fil;

void printf_log_error(char* op, FRESULT* fr) {
    printf("f_%s(%s) error: %s (%d)\n", op, FILENAME, FRESULT_str(*fr), *fr);
}

void unmount(uint gpio, uint32_t events) {
    f_unmount("");
}

void setup_fs(void) {
    gpio_init(SD_POWER_DETECT_PIN);
    gpio_set_dir(SD_POWER_DETECT_PIN, GPIO_IN);
    gpio_pull_up(SD_POWER_DETECT_PIN);
    gpio_set_irq_enabled_with_callback(SD_POWER_DETECT_PIN, GPIO_IRQ_EDGE_FALL, true, &unmount);

    sd_init_driver();

    FRESULT fr = f_mount(&fs, "", 1);
    if (fr != FR_OK) {
        printf_log_error("mount", &fr);
        return;
    }

    fr = f_open(&fil, FILENAME, FA_OPEN_APPEND | FA_WRITE);

    if (fr != FR_OK) {
        printf_log_error("open", &fr);
        return;
    }
}

void write_buffered_logs(log_t *logs, int size) {
    char expanded_log[] = "";

    for (int i = 0; i < size; i++) {
        log_t log = logs[i];
        char buf[128];
        snprintf(buf, sizeof(buf), "%d, %f, %ld, %d, %d\n", to_ms_since_boot(get_absolute_time()), log.uv, log.press_data, log.direction, log.temperature);
        strcat(expanded_log, buf);
    }

    UINT bw;
    FRESULT fr = f_write(&fil, expanded_log, strlen(expanded_log), &bw);

    if (fr != FR_OK) {
        printf_log_error("write", &fr);
    } else if (bw < strlen(expanded_log)) {
        printf("Failed to properly write log. bw < strlen(expanded_log). This will not be retried.");
    }

    fr = f_sync(&fil);
    if (fr != FR_OK) {
        printf_log_error("sync", &fr);
    }
}