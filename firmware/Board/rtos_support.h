#ifndef DESKLIGHT_RTOS_SUPPORT_H
#define DESKLIGHT_RTOS_SUPPORT_H
#include <stdint.h>
uint64_t rtos_clock_us(void);
void rtos_start(void);
void rtos_report(void (*output)(const char *));
void rtos_trace(void *task);
void rtos_capture_preemption(void *expected_task);
void rtos_assert(unsigned line);
extern volatile unsigned rtos_running;
#endif
