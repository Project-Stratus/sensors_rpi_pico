// int setup_fs();
// void write_log(char *msg);

#include <stdint.h>

#ifndef LOG_H
#define LOG_H

typedef struct
{
    uint32_t timestamp;
    long press_data;
    int direction;   // int
    int temperature; // int
    // long
} log_t;

void write_result(log_t *);
void setup_fs();
void write_buffered_logs(log_t *logs, int size);

#endif