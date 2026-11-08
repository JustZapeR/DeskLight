#include "board.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rtos_support.h"
#include "measure.h"
#include <stdio.h>
#include "../Desk/format.h"

volatile unsigned rtos_running;
static uint32_t switches, tick_n, tick_min=UINT32_MAX, tick_max;
static uint64_t tick_sum;
static struct { uint32_t us; void *task; } trace[32];
static unsigned trace_n;
static void *idle_identity;
static void *current_identity;
static volatile unsigned trace_remaining,trace_frozen;

void rtos_capture_preemption(void *expected_task)
{
    if(current_identity==expected_task && !trace_frozen && !trace_remaining)trace_remaining=8;
}

uint64_t rtos_clock_us(void)
{
    uint32_t saved=__get_PRIMASK(); __disable_irq();
    uint32_t ms=HAL_GetTick(), val=SysTick->VAL, load=SysTick->LOAD;
    if(SCB->ICSR & SCB_ICSR_PENDSTSET_Msk) {
        ms+=rtos_running ? 1000/configTICK_RATE_HZ : 1;
        val=SysTick->VAL;
    }
    __set_PRIMASK(saved);
    return (uint64_t)ms*1000+(load-val)/(SystemCoreClock/1000000u);
}
void rtos_trace(void *task)
{
    GPIOA->BSRR=task==idle_identity ? (uint32_t)GPIO_PIN_9<<16:GPIO_PIN_9;
    current_identity=task;
    switches++;
    if(trace_frozen)return;
    /* A bounded final window, exported only after the timing scenario. */
    unsigned i=trace_n++%32;
    trace[i].us=(uint32_t)rtos_clock_us(); trace[i].task=task;
    if(trace_remaining && --trace_remaining==0)trace_frozen=1;
}
extern void rtos_tick_handler(void);
void SysTick_Handler(void)
{
    uint32_t began=SysTick->VAL;
    for(unsigned i=0;i<(rtos_running ? 1000/configTICK_RATE_HZ : 1);i++) HAL_IncTick();
    if(rtos_running) {
        GPIOA->BSRR=GPIO_PIN_8;
#ifdef DESKLIGHT_OS_BENCH
        extern void os_bench_tick(void);
        os_bench_tick();
#endif
        rtos_tick_handler();
        GPIOA->BSRR=(uint32_t)GPIO_PIN_8<<16;
        uint32_t after=SysTick->VAL;
        uint32_t dt=(began>=after ? began-after : began+SysTick->LOAD+1-after)/(SystemCoreClock/1000000u);
        if(dt<tick_min)tick_min=dt;
        if(dt>tick_max)tick_max=dt;
        tick_sum+=dt;tick_n++;
    }
}
static void fatal(const char *kind,unsigned value)
{
    __disable_irq();
    char text[80];int n=desk_format(text,sizeof text,"FATAL kind=%s value=%u t=%lu\r\n",kind,value,(unsigned long)HAL_GetTick());
    for(int i=0;i<n;i++){while(!(USART2->ISR & USART_ISR_TXE_TXFNF)){} USART2->TDR=(uint8_t)text[i];}
    for(;;){}
}
void rtos_assert(unsigned line) { fatal("assert",line); }
void vApplicationStackOverflowHook(TaskHandle_t task,char *name)
{ (void)task;(void)name;fatal("stack",0); }
void vApplicationMallocFailedHook(void) { fatal("heap",0); }
void vApplicationGetIdleTaskMemory(StaticTask_t **t,StackType_t **s,uint32_t *n)
{
    static StaticTask_t tcb;static StackType_t stack[configMINIMAL_STACK_SIZE];
    idle_identity=&tcb;*t=&tcb;*s=stack;*n=configMINIMAL_STACK_SIZE;
}
/* The dispatcher also runs on desk: these diagnostic arrays belong to work. */
__attribute__((noinline)) void rtos_report(void (*output)(const char *))
{
    TaskStatus_t tasks[3]; uint64_t total=0;
    unsigned n=(unsigned)uxTaskGetSystemState(tasks,3,&total);
    char text[256];
    for(unsigned i=0;i<n;i++) {
        desk_format(text,sizeof text,"TASK name=%s handle=%08lX priority=%u runtime_us=%lu runtime_hi=%lu free_min_words=%u total_us=%lu total_hi=%lu\r\n",
            tasks[i].pcTaskName,(unsigned long)tasks[i].xHandle,(unsigned)tasks[i].uxCurrentPriority,
            (unsigned long)tasks[i].ulRunTimeCounter,(unsigned long)(tasks[i].ulRunTimeCounter>>32),
            (unsigned)tasks[i].usStackHighWaterMark,(unsigned long)total,(unsigned long)(total>>32));output(text);
    }
    desk_format(text,sizeof text,"OS tick_hz=%u switches=%lu tick_n=%lu tick_min_us=%lu tick_avg_us=%lu tick_max_us=%lu heap_total=%u heap_free=%u heap_min=%u msp_used=%lu msp_reserve=768 trace_frozen=%u\r\n",
        (unsigned)configTICK_RATE_HZ,(unsigned long)switches,(unsigned long)tick_n,
        (unsigned long)(tick_n ? tick_min:0),(unsigned long)(tick_n ? tick_sum/tick_n:0),
        (unsigned long)tick_max,(unsigned)configTOTAL_HEAP_SIZE,(unsigned)xPortGetFreeHeapSize(),
        (unsigned)xPortGetMinimumEverFreeHeapSize(),(unsigned long)measure_stack_used(),trace_frozen);output(text);
    unsigned end=trace_n,count=end<32?end:32;
    uint32_t times[32];void *handles[32];
    taskENTER_CRITICAL();
    for(unsigned k=end-count;k<end;k++){times[k%32]=trace[k%32].us;handles[k%32]=trace[k%32].task;}
    taskEXIT_CRITICAL();
    for(unsigned k=end-count;k<end;k++) {
        unsigned i=k%32;
        desk_format(text,sizeof text,"TRACE t_us=%lu task=%08lX\r\n",(unsigned long)times[i],(unsigned long)handles[i]);output(text);
    }
}
