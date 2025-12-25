// #include "sd_card.h"
// #include "ff.h"

// const char *logfile = "sensorlogs.csv";

// int setup_fs()
// {
//     sd_init_driver();
//     sd_card_t *sd = sd_get_by_drive_prefix("0:/");

//     FRESULT fr = f_mount(&sd->state.fatfs, sd_get_drive_prefix(sd), 1);
//     if (fr == FR_OK)
//     {
//         printf("Successfully mounted SD Card file-system.");
//     }
//     else
//     {
//         printf("Mount failed: %d\n", fr);
//         return -1;
//     }
// }

// void write_log(char *msg)
// {
//     uint32_t timestamp = to_ms_since_boot(get_absolute_time());
//     char buffer[256];

//     sprintf(buffer, "%u::%s", timestamp, msg);

//     FIL file;
//     FRESULT fr = f_open(&file, logfile, FA_WRITE | FA_OPEN_APPEND);

//     if (fr == FR_OK)
//     {
//         UINT bw;
//         fr = f_write(&file, buffer, strlen(buffer), &bw);
//         if (fr != FR_OK)
//         {
//             printf("Log file was opened, but failed to write log.");
//         }

//         f_close(&file);
//     }
// }

#include "f_util.h"
#include "ff.h"
#include <stdint.h>
#include <pico/time.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "hw_config.h"
#include "logging.h"
#include <string.h>

#define FILENAME "data_log.csv"

static FATFS fs;
static FIL fil;

void printf_log_error(char* op, FRESULT* fr) {
    printf("f_%s(%s) error: %s (%d)\n", op, FILENAME, FRESULT_str(*fr), *fr);
}

void setup_fs(void) {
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