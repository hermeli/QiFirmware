
#include <stdint.h>
#include <stdlib.h>
#include "stm32l1xx.h"
#include "sys_config.h"

#pragma location=".eeprom"
const sys_config_t sys_config = {
	.id = 0,
	.range_switch = 2750, 			// (value * 3.3V * 220R / (10k22 * 4095) = ~47.7mV
	.sample_freq = 3.5358e3 * 2.0,
	.low_range_amp = {3.123e-6, 2.013e-3},
	.low_range_adc = {304, 40435},
	.high_range_amp = {3.123e-3, 300.013e-3},
	.high_range_adc = {334, 50435},

/*	.v_range_volt = {0.1, 4.0},
	.v_range_adc = {1000, 40000},
*/        
                
        .adc_zero_offset = 0.0,
        .adc_zero_offset_stabilization = 512,    // stabilisation time
        .adc_zero_offset_samples = 1024 * 8,
};

float sc_adc_zero_offset = 0.0;


//! ceil division
#define __CEIL_DIV(a, divisor) (((a) + (divisor) - 1) / (divisor))
//! nearest division
#define __NEAR_DIV(a, divisor) (((a) + ((divisor) / 2 )) / (divisor))

/**
*/
void eeprom_write_f(const volatile uint32_t *eeprom, const uint32_t *data, size_t len)
{
  DATA_EEPROM_Unlock();
  FLASH_ClearFlag(FLASH_FLAG_EOP|FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR
            | FLASH_FLAG_SIZERR | FLASH_FLAG_OPTVERR | FLASH_FLAG_OPTVERRUSR);

  uint16_t j;
  uint16_t n = __CEIL_DIV(len, 4);
  for(j = 0; j < n; j ++)
  {
    if (data[j] != eeprom[j])
    {
      // update
      while (eeprom[j] != 0)
      {
        // delete -> 0
        DATA_EEPROM_EraseWord((uint32_t)&eeprom[j]);
      }

      // write data
      for(;;)
      {
        FLASH_Status FLASHStatus;
        FLASHStatus = DATA_EEPROM_FastProgramWord((uint32_t)&eeprom[j], data[j]);
        if(FLASHStatus != FLASH_COMPLETE)
        {
          FLASH_ClearFlag(FLASH_FLAG_EOP|FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_SIZERR | FLASH_FLAG_OPTVERR);
        }
        else if (data[j] == eeprom[j])
        {
          break;
        }
      }
    }
  }
  DATA_EEPROM_Lock();
}

