/*
 * FreeRTOS Kernel V11.1.0 configuration for Baja ECU (STM32F103C8 / Cortex-M3).
 *
 * Tuned for 20 KB SRAM: static-only allocation, software timers disabled,
 * stack overflow checking enabled.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>
extern uint32_t SystemCoreClock;

/* Scheduler and timing */
#define configUSE_PREEMPTION                        1
#define configUSE_TIME_SLICING                      1
#define configCPU_CLOCK_HZ                          ( SystemCoreClock )
#define configTICK_RATE_HZ                          ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                        ( 5 )
#define configMINIMAL_STACK_SIZE                    ( ( uint16_t ) 128 ) /* 512 bytes */
#define configMAX_TASK_NAME_LEN                     ( 12 )
#define configTICK_TYPE_WIDTH_IN_BITS               TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                     1

/* Memory allocation: static-only for deterministic ECU RAM usage */
#define configSUPPORT_STATIC_ALLOCATION             1
#define configSUPPORT_DYNAMIC_ALLOCATION            0
#define configKERNEL_PROVIDED_STATIC_MEMORY         1

/* Kernel features */
#define configUSE_TASK_NOTIFICATIONS                1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES       1
#define configUSE_MUTEXES                           1
#define configUSE_RECURSIVE_MUTEXES                 0
#define configUSE_COUNTING_SEMAPHORES               1
#define configQUEUE_REGISTRY_SIZE                   0
#define configUSE_QUEUE_SETS                        0

/* Hooks and diagnostics */
#define configUSE_IDLE_HOOK                         0
#define configUSE_TICK_HOOK                         0
#define configUSE_MALLOC_FAILED_HOOK                0
#define configCHECK_FOR_STACK_OVERFLOW              2
#define configUSE_TRACE_FACILITY                    0
#define configGENERATE_RUN_TIME_STATS               0
#define configUSE_APPLICATION_TASK_TAG              0

/* Software timers (disabled to save one task stack + queue on 20 KB RAM) */
#define configUSE_TIMERS                            0

/* Co-routines (deprecated) */
#define configUSE_CO_ROUTINES                       0

/* Optional API functions */
#define INCLUDE_vTaskPrioritySet                    1
#define INCLUDE_uxTaskPriorityGet                   1
#define INCLUDE_vTaskDelete                         0
#define INCLUDE_vTaskSuspend                        1
#define INCLUDE_xTaskDelayUntil                     1
#define INCLUDE_vTaskDelay                          1
#define INCLUDE_uxTaskGetStackHighWaterMark         1
#define INCLUDE_xTaskGetSchedulerState              1
#define INCLUDE_xSemaphoreGetMutexHolder            0
#define INCLUDE_eTaskGetState                       0

/* Cortex-M3 interrupt priorities (4 priority bits on STM32F103) */
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS                         __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                         4
#endif

/* Lowest numeric priority for FreeRTOS kernel (SysTick, PendSV) */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         0x0f

/*
 * Highest interrupt priority allowed to call FreeRTOS *FromISR APIs.
 * Numerically lower values have higher priority. Never set to 0.
 */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* Assert handler: disable interrupts and halt (wire to safe-state later) */
#define configASSERT( x ) \
    if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* Map FreeRTOS port handlers to CMSIS vector table names */
#define vPortSVCHandler                             SVC_Handler
#define xPortPendSVHandler                          PendSV_Handler
#define xPortSysTickHandler                         SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
