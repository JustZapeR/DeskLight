#include "board.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "rtos_support.h"
#include "../Desk/format.h"
#include <string.h>
#ifndef BENCH_STACK_WORDS
#define BENCH_STACK_WORDS 96
#endif

/* Deliberate scheduler faults live in a separate measured ELF. They do not
 * replace product scenarios or claim sensor/flash behavior. */
static TaskHandle_t high_task,low_task,mid_task;
static SemaphoreHandle_t resource;
static volatile unsigned phase,low_count,mid_count,tick_count;
static volatile uint64_t origin;
static void print(const char *text)
{
    while(*text){while(!(USART2->ISR & USART_ISR_TXE_TXFNF)){}USART2->TDR=(uint8_t)*text++;}
}
static void busy(uint32_t us)
{
    uint64_t until=rtos_clock_us()+us;
    while(rtos_clock_us()<until)__NOP();
}
void os_bench_tick(void)
{
    if(phase==3 && ++tick_count%50==0) {
        origin=rtos_clock_us();GPIOA->BSRR=GPIO_PIN_7;
        BaseType_t woken=pdFALSE;vTaskNotifyGiveFromISR(high_task,&woken);portYIELD_FROM_ISR(woken);
    }
}
static void low(void *arg)
{
    (void)arg;
    for(;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        if(phase==1) {
            xSemaphoreTake(resource,portMAX_DELAY);
            xTaskNotifyGive(high_task);
            busy(2000);
            xSemaphoreGive(resource);
        } else if(phase==2) {
            origin=rtos_clock_us();GPIOA->BSRR=GPIO_PIN_7;
            xTaskNotifyGive(high_task);
        } else if(phase==4) {
            while(phase==4){low_count++;vTaskDelay(1);}
        }
    }
}
static void medium(void *arg)
{
    (void)arg;
    for(;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        if(phase==1)busy(10000);
        else if(phase==4)while(phase==4){mid_count++;vTaskDelay(1);}
    }
}
static void report_snapshot(const char *label)
{
    TaskStatus_t status[4];uint64_t total;
    unsigned n=(unsigned)uxTaskGetSystemState(status,4,&total);
    char text[170];
    for(unsigned i=0;i<n;i++) {
        desk_format(text,sizeof text,"BENCH_TASK phase=%s name=%s runtime_us=%lu free_words=%u total_us=%lu\r\n",label,status[i].pcTaskName,
            (unsigned long)status[i].ulRunTimeCounter,(unsigned)status[i].usStackHighWaterMark,(unsigned long)total);print(text);
    }
}
static void high(void *arg)
{
    (void)arg;char text[180];vTaskDelay(pdMS_TO_TICKS(5000));
    print("BENCH boot FreeRTOS=11.1.0 port=ARM_CM0 clock=SysTick_VAL_48MHz\r\n");
    if(DESKLIGHT_OS_BENCH==2) {
        /* This allocation cannot fit in configTOTAL_HEAP_SIZE. The real
         * allocator calls the fatal hook, before returning to the caller. */
        print("HEAP before oversized queue create\r\n");
        QueueHandle_t created=xQueueCreate(64,16);
        desk_format(text,sizeof text,"HEAP create_ok=%u config_bytes=%u free=%u min=%u\r\n",created!=NULL,
            (unsigned)configTOTAL_HEAP_SIZE,(unsigned)xPortGetFreeHeapSize(),(unsigned)xPortGetMinimumEverFreeHeapSize());print(text);
        if(created)vQueueDelete(created);
        print("BENCH complete\r\n");
    } else {
        StaticSemaphore_t semaphore;
        for(unsigned mutex=0;mutex<2;mutex++) {
            resource=mutex ? xSemaphoreCreateMutexStatic(&semaphore):xSemaphoreCreateBinaryStatic(&semaphore);
            if(!mutex)xSemaphoreGive(resource);
            phase=1;
            for(unsigned i=0;i<32;i++) {
                xTaskNotifyGive(low_task);ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
                xTaskNotifyGive(mid_task);
                uint64_t start=rtos_clock_us();GPIOA->BSRR=GPIO_PIN_4;
                xSemaphoreTake(resource,portMAX_DELAY);
                uint32_t wait=(uint32_t)(rtos_clock_us()-start);
                GPIOA->BSRR=(uint32_t)GPIO_PIN_4<<16;
                xSemaphoreGive(resource);
                desk_format(text,sizeof text,"INVERSION mutex=%u event=%u wait_us=%lu\r\n",mutex,i,(unsigned long)wait);print(text);
                vTaskDelay(pdMS_TO_TICKS(20));
            }
        }
        phase=2;
        for(unsigned i=0;i<32;i++) {
            xTaskNotifyGive(low_task);ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
            GPIOA->BSRR=GPIO_PIN_1;
            uint32_t dt=(uint32_t)(rtos_clock_us()-origin);
            GPIOA->BSRR=(uint32_t)(GPIO_PIN_7|GPIO_PIN_1)<<16;
            desk_format(text,sizeof text,"SWITCH event=%u delay_us=%lu\r\n",i,(unsigned long)dt);print(text);
            vTaskDelay(2);
        }
        phase=3;tick_count=0;
        for(unsigned i=0;i<32;i++) {
            ulTaskNotifyTake(pdTRUE,portMAX_DELAY);GPIOA->BSRR=GPIO_PIN_1;
            uint32_t dt=(uint32_t)(rtos_clock_us()-origin);
            GPIOA->BSRR=(uint32_t)(GPIO_PIN_7|GPIO_PIN_1)<<16;
            desk_format(text,sizeof text,"ISR_TASK event=%u delay_us=%lu\r\n",i,(unsigned long)dt);print(text);
        }
        phase=4;xTaskNotifyGive(low_task);xTaskNotifyGive(mid_task);vTaskDelay(pdMS_TO_TICKS(50));
        report_snapshot("before_starve");
        unsigned before_low=low_count,before_mid=mid_count;
        uint64_t began=rtos_clock_us();busy(100000);
        unsigned after_low=low_count,after_mid=mid_count;
        uint32_t dt=(uint32_t)(rtos_clock_us()-began);
        desk_format(text,sizeof text,"STARVE busy_us=%lu low_before=%u low_after=%u mid_before=%u mid_after=%u\r\n",
            (unsigned long)dt,before_low,after_low,before_mid,after_mid);print(text);
        phase=0;vTaskDelay(2);report_snapshot("after_starve");
        StaticQueue_t queue;uint8_t bytes[4*sizeof(unsigned)];
        QueueHandle_t q=xQueueCreateStatic(4,sizeof(unsigned),bytes,&queue);
        unsigned accepted=0,lost=0,v;
        for(v=0;v<100;v++){if(xQueueSend(q,&v,1)==pdPASS)accepted++;else lost++;}
        unsigned received=0;while(xQueueReceive(q,&v,0)==pdPASS)received++;
        desk_format(text,sizeof text,"QUEUE capacity=4 sent=100 accepted=%u timeout_lost=%u received=%u\r\n",accepted,lost,received);print(text);
        report_snapshot("final");print("BENCH complete\r\n");
    }
    for(;;)vTaskDelay(1000);
}
static struct { StackType_t guard[128];StackType_t stack[BENCH_STACK_WORDS]; } small;
__attribute__((noinline)) static void overflow_frame(void)
{
    volatile uint8_t bytes[384];
    for(unsigned i=0;i<sizeof bytes;i++)bytes[i]=(uint8_t)i;
    print("STACK oversized frame written; yielding\r\n");
    vTaskDelay(1);
    unsigned changed=0;
    for(unsigned i=0;i<128;i++)if(small.guard[i]!=0x73737373u)changed++;
    char text[160];desk_format(text,sizeof text,"STACK hook_disabled=%u guard_changed_words=%u retained=%u reserve_words=%u free_min_words=%u\r\n",
        configCHECK_FOR_STACK_OVERFLOW==0,changed,(unsigned)bytes[21],(unsigned)BENCH_STACK_WORDS,(unsigned)uxTaskGetStackHighWaterMark(NULL));print(text);
    print("BENCH complete\r\n");
    for(;;)vTaskDelay(1000);
}
static void stack_fault(void *arg)
{
    (void)arg;vTaskDelay(pdMS_TO_TICKS(5000));overflow_frame();
}
void os_bench_start(void)
{
    GPIO_InitTypeDef pin={0};pin.Pin=GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_7|GPIO_PIN_8;
    pin.Mode=GPIO_MODE_OUTPUT_PP;HAL_GPIO_Init(GPIOA,&pin);
    static StaticTask_t tcbs[3];static StackType_t high_stack[512],low_stack[160],mid_stack[160];
    if(DESKLIGHT_OS_BENCH==3) {
        for(unsigned i=0;i<128;i++)small.guard[i]=0x73737373u;
        high_task=xTaskCreateStatic(stack_fault,"fault",BENCH_STACK_WORDS,NULL,3,small.stack,&tcbs[0]);
    } else {
        high_task=xTaskCreateStatic(high,"high",512,NULL,3,high_stack,&tcbs[0]);
        low_task=xTaskCreateStatic(low,"low",160,NULL,1,low_stack,&tcbs[1]);
        mid_task=xTaskCreateStatic(medium,"mid",160,NULL,2,mid_stack,&tcbs[2]);
    }
    rtos_running=1;vTaskStartScheduler();rtos_assert(__LINE__);
}
