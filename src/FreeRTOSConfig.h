#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ---- Scheduler -------------------------------------------------------------*/
#define configUSE_PREEMPTION   1
#define configUSE_TIME_SLICING 1
/* Cortex-M can pick the highest-priority ready task with a single CLZ. */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0

/* ---- Clocking --------------------------------------------------------------*/
/* HCLK feeds SysTick directly (the CM4F port defaults configSYSTICK_CLOCK_HZ
 * to configCPU_CLOCK_HZ, and keeps SysTick on the core clock, not HCLK/8). */
#define configCPU_CLOCK_HZ (96000000UL)
#define configTICK_RATE_HZ ((TickType_t)1000)

/* ---- Tasks / memory --------------------------------------------------------*/
#define configMAX_PRIORITIES     (7)
#define configMINIMAL_STACK_SIZE ((uint16_t)128) /* words */
#define configMAX_TASK_NAME_LEN  (16)
#define configUSE_16_BIT_TICKS   0
#define configIDLE_SHOULD_YIELD  1

/* heap_4: 40 KiB of the 128 KiB SRAM reserved for the kernel allocator.
 * Watch the real ceiling with xPortGetFreeHeapSize() once tasks are running. */
#define configSUPPORT_STATIC_ALLOCATION  0
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configTOTAL_HEAP_SIZE            ((size_t)(40 * 1024))
#define configAPPLICATION_ALLOCATED_HEAP 0

/* ---- Synchronisation primitives (shared_state.h mutexes) -------------------*/
#define configUSE_MUTEXES             1
#define configUSE_RECURSIVE_MUTEXES   1
#define configUSE_COUNTING_SEMAPHORES 1
#define configQUEUE_REGISTRY_SIZE     8

/* ---- Hooks / runtime checks ------------------------------------------------*/
#define configUSE_IDLE_HOOK          0
#define configUSE_TICK_HOOK          0
#define configUSE_MALLOC_FAILED_HOOK 1
/* 2 = pattern + stack-pointer overflow check. Needs vApplicationStackOverflow-
 * Hook(). Keep on through bring-up to catch undersized task stacks early. */
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_TRACE_FACILITY       1

/* ---- Software timer service task -------------------------------------------*/
#define configUSE_TIMERS             1
#define configTIMER_TASK_PRIORITY    (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH     10
#define configTIMER_TASK_STACK_DEPTH (configMINIMAL_STACK_SIZE * 2)

/* ---- Co-routines (unused) --------------------------------------------------*/
#define configUSE_CO_ROUTINES           0
#define configMAX_CO_ROUTINE_PRIORITIES (2)

/* ---- Optional API ----------------------------------------------------------*/
#define INCLUDE_vTaskPrioritySet          1
#define INCLUDE_uxTaskPriorityGet         1
#define INCLUDE_vTaskDelete               1
#define INCLUDE_vTaskSuspend              1
#define INCLUDE_vTaskDelayUntil           1
#define INCLUDE_vTaskDelay                1
#define INCLUDE_xTaskGetSchedulerState    1
#define INCLUDE_xTaskGetCurrentTaskHandle 1
/* Stack high-water marks logged on UART (Phase 2 checklist). */
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle      1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTimerPendFunctionCall      1

/* ---- Cortex-M interrupt priorities -----------------------------------------*/
/* STM32F4 implements the upper 4 bits of each 8-bit NVIC priority register. */
#ifdef __NVIC_PRIO_BITS
#define configPRIO_BITS __NVIC_PRIO_BITS
#else
#define configPRIO_BITS 4
#endif

/* Lowest urgency the kernel uses (PendSV/SysTick run here). */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY 15
/* Highest-urgency level still allowed to call ...FromISR() APIs. Any ISR that
 * calls a FreeRTOS API MUST have a numeric priority >= this value (i.e. equal
 * or lower urgency). Must be non-zero. See RTOS-Cortex-M3-M4.html. */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5

/* Derived 8-bit values the port writes to the NVIC/BASEPRI (top nibble). */
#define configKERNEL_INTERRUPT_PRIORITY                                                            \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY                                                       \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ---- Map kernel handlers onto our vector-table symbols ---------------------*/
/* startup.c declares the Cortex core exceptions with libopencm3 names and the
 * weak default_isr alias; these remaps give port.c the strong definitions that
 * override them (and keep port.c's vector self-asserts valid). */
#define vPortSVCHandler     sv_call_handler
#define xPortPendSVHandler  pend_sv_handler
#define xPortSysTickHandler sys_tick_handler

/* ---- configASSERT ----------------------------------------------------------*/
/* Trap configuration/priority mistakes under the debugger instead of letting
 * them surface as an opaque hard fault. Mirrors startup.c's default_isr park. */
#ifndef NDEBUG
#define configASSERT(x)                                                                            \
    if ((x) == 0) {                                                                                \
        taskDISABLE_INTERRUPTS();                                                                  \
        for (;;) {                                                                                 \
            __asm__ volatile("bkpt 0");                                                            \
        }                                                                                          \
    }
#endif

#endif /* FREERTOS_CONFIG_H */
