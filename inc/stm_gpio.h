
#include "std_mcu.h"
#include <stdbool.h>

/// read gpio input state
#define GPIO_GET_ISTATE_F(p) ((bool)(p ## _GPIOPORT->IDR & p ## _GPIOPIN))

/// set the output state atomic
#define GPIO_SET_OSTATE_F(p, s) ((*(__IO uint32_t*)&p ## _GPIOPORT->BSRRL) = s ? (p ## _GPIOPIN) : (p ## _GPIOPIN << 16))

/// GPIO_PuPd_UP | GPIO_PuPd_DOWN | GPIO_PuPd_NOPULL
#define GPIO_SET_PUPD_F(pin, pupd) \
  RDMDWR_SHL_F(pin ## _GPIOPORT->PUPDR,   pin ## _GPIOBIT * 2, 3, pupd)

/// GPIO_Mode_OUT | GPIO_Mode_IN | GPIO_Mode_AN | GPIO_Mode_AF
#define GPIO_SET_MODE_F(pin, mode) \
  RDMDWR_SHL_F(pin ## _GPIOPORT->MODER,   pin ## _GPIOBIT * 2, 3, mode)


/// port configuration as output
#define GPIO_CFG_AS_OUTPUT_F(pin, otype) \
{ \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OSPEEDR, pin ## _GPIOBIT * 2, 3, GPIO_Speed_400KHz); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OTYPER,  pin ## _GPIOBIT,     1, otype); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->PUPDR,   pin ## _GPIOBIT * 2, 3, GPIO_PuPd_NOPULL); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->MODER,   pin ## _GPIOBIT * 2, 3, GPIO_Mode_OUT); \
}

#define GPIO_CFG_AS_INPUT_F(pin, pupd) \
{ \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OSPEEDR, pin ## _GPIOBIT * 2, 3, GPIO_Speed_400KHz); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OTYPER,  pin ## _GPIOBIT,     1, GPIO_OType_PP); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->PUPDR,   pin ## _GPIOBIT * 2, 3, pupd); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->MODER,   pin ## _GPIOBIT * 2, 3, GPIO_Mode_IN); \
}

#define GPIO_CFG_AS_ANALOG_F(pin) \
{ \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OSPEEDR, pin ## _GPIOBIT * 2, 3, GPIO_Speed_400KHz); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OTYPER,  pin ## _GPIOBIT,     1, GPIO_OType_PP); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->PUPDR,   pin ## _GPIOBIT * 2, 3, GPIO_PuPd_NOPULL); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->MODER,   pin ## _GPIOBIT * 2, 3, GPIO_Mode_AN); \
}

#define GPIO_CFG_AS_AFR_F(pin, afr, pupd, otype) \
{ \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OSPEEDR, pin ## _GPIOBIT * 2, 3, GPIO_Speed_400KHz); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->OTYPER,  pin ## _GPIOBIT,     1, otype); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->PUPDR,   pin ## _GPIOBIT * 2, 3, pupd); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->MODER,   pin ## _GPIOBIT * 2, 3, GPIO_Mode_AF); \
  RDMDWR_SHL_F(pin ## _GPIOPORT->AFR[pin ## _GPIOBIT / 16], (pin ## _GPIOBIT * 4) % 32, 0xF, afr); \
}
