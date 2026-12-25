#include "board.hpp"

#include <cstddef>
#include <stm32f1xx_hal.h>

namespace {

struct BoardPin {
  GPIO_TypeDef *Port;
  GPIO_PinState State;
  GPIO_InitTypeDef Data;
};

// Add gpio pins which are being used here.
// NOTE: Set pins handling relay to pull down, ie all default pin modes must be
// in their safe state
enum class OutPin : size_t { StatusLed = 0, OnBoardLed, Count };

const BoardPin OutputPins[] = {
    {GPIOA,
     GPIO_PIN_SET,
     {GPIO_PIN_5, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_LOW}},
    {GPIOC,
     GPIO_PIN_RESET, // Active LOW
     {GPIO_PIN_13, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_LOW}},
};

inline const BoardPin &get_pin(OutPin p) {
  return OutputPins[static_cast<size_t>(p)];
}

IWDG_HandleTypeDef gIWDG;

} // namespace

void board::init() {
  // We are using every gpio bank, so turn them all on.
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  HAL_Init();

  // Enable the clocks
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();

  __HAL_AFIO_REMAP_SWJ_NOJTAG();

  // Setup main clock tree
  RCC_OscInitTypeDef oscConfig = {0};
  oscConfig.OscillatorType = RCC_OSCILLATORTYPE_HSE;

  oscConfig.HSEState = RCC_HSE_ON;
  oscConfig.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  oscConfig.PLL.PLLState = RCC_PLL_ON;
  oscConfig.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  oscConfig.PLL.PLLMUL = RCC_PLL_MUL9;

  if (HAL_RCC_OscConfig(&oscConfig) != HAL_OK) {
    board::safe_state();
  }

  // Setup clock for peripherals
  RCC_ClkInitTypeDef clkConfig = {0};

  clkConfig.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 |
                        RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_SYSCLK;
  clkConfig.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clkConfig.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clkConfig.APB1CLKDivider = RCC_HCLK_DIV2;
  clkConfig.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&clkConfig, FLASH_LATENCY_2) != HAL_OK) {
    board::safe_state();
  }

  // Setup clock for adc
  RCC_PeriphCLKInitTypeDef periClkConfig = {0};
  periClkConfig.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  periClkConfig.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&periClkConfig) != HAL_OK) {
    board::safe_state();
  }

  for (auto pin : OutputPins) {
    HAL_GPIO_WritePin(pin.Port, pin.Data.Pin, pin.State);
    HAL_GPIO_Init(pin.Port, &pin.Data);
  }

#ifdef NDEBUG
  gIWDG.Instance = IWDG;
  gIWDG.Init.Prescaler = IWDG_PRESCALER_64;
  gIWDG.Init.Reload = 625;
  if (HAL_IWDG_Init(&gIWDG) != HAL_OK) {
    board::safe_state();
  }
#endif // !DEBUG
}

void board::set_status_led(bool state) {
  const BoardPin &led_pin = get_pin(OutPin::StatusLed);

  HAL_GPIO_WritePin(led_pin.Port, led_pin.Data.Pin,
                    state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void board::safe_state() {
  __disable_irq();

  // Set pins to safe state.
  for (const auto &pin : OutputPins) {
    HAL_GPIO_WritePin(pin.Port, pin.Data.Pin, pin.State);
  }
  // We do not need to switch i2c or any peripherals off as actuators become
  // disabled the moment the relays are turned off.

  board::set_status_led(false); // Status LED off, board led on indicates fault.

  for (;;) {
  } // GDB will probably be reset by the IWDG
}

void board::pat_the_dog() { HAL_IWDG_Refresh(&gIWDG); }

extern "C" {
void HardFault_Handler() { board::safe_state(); }
void MemManage_Handler() { board::safe_state(); }
void BusFault_Handler() { board::safe_state(); }
void UsageFault_Handler() { board::safe_state(); }
void Error_Handler() { board::safe_state(); }
}
