#include "main.h"
#include "bsp/board.hpp"
#include <FreeRTOS.h>
#include <task.h>
#include <timers.h>

#include <stm32f1xx_hal.h>

int main(void) {
  board::init();

  // xTaskCreate(blinky::blinkTask, "blinky", configMINIMAL_STACK_SIZE, NULL,
  //             tskIDLE_PRIORITY + 1, NULL);
  vTaskStartScheduler();

  for (;;)
    ;
  board::safe_state();
  return 0;
}

// Hooks
extern "C" {
void vApplicationTickHook(void) { HAL_IncTick(); }

void vApplicationIdleHook(void) {}

void vApplicationMallocFailedHook(void) {
  board::safe_state();
  for (;;)
    ;
}

void vApplicationStackOverflowHook(TaskHandle_t pxTask, char *pcTaskName) {
  (void)pcTaskName;
  (void)pxTask;

  board::safe_state();
  for (;;)
    ;
}
}
