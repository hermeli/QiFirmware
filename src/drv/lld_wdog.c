/*!\file
  <!----------------------------------------------------------------------------------

       (c) Copyright        Kaba AG, R&D Electronics, CH-8620 Wetzikon

  ----------------------------------------------------------------------------------->

  - Project           : Bachtel
  - Subsystem         : LLD
  - Functional Block  : Watchdog
  - Module            : WDOD

  Includes all functions to handle the watchdog.

  <!--SVN Info----------------------------------------------------------------------->
  $HeadURL: http://development.ksw:8080/svn/KswHardware/Produktionsmittel/Qi/Firmware/src/drv/lld_wdog.c $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $
*/


#include <intrinsics.h>
#include "lld_wdog.h"
#include "stm32l1xx.h"


/** Enable and start the watchdog
*************************************************************************************/
void wdog_init_f(void)
{
#ifndef _DEBUG
  /* Check if the system has resumed from IWDG reset */
  if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET)
  {
   /* IWDGRST flag set */
   //GPIO_SetBits(LED_GPIO_PORT, LED_RED_GPIO_PIN);

    /* Clear reset flags */
    RCC_ClearFlag();
  }

  uint32_t LsiFreq = 40000u;

  /* IWDG timeout equal to 250 ms (the timeout may varies due to LSI frequency
     dispersion) */
  /* Enable write access to IWDG_PR and IWDG_RLR registers */
  IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

  /* IWDG counter clock: LSI/32 */
  IWDG_SetPrescaler(IWDG_Prescaler_64);

  /* Set counter reload value to obtain 250ms IWDG TimeOut.
     Counter Reload Value = 1000ms/IWDG counter clock period
                          = 1000ms / (LSI/64)
                          = 1s / (LsiFreq/64)
                          = LsiFreq/(64 * 1)
                          = LsiFreq/64
   */
  IWDG_SetReload(LsiFreq / 64);

  /* Reload IWDG counter */
  IWDG_ReloadCounter();

  /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
  IWDG_Enable();


#endif
}


/**  Feed the watchdog
************************************************************************************/
void wdog_feed_f(void)
{
  // Retrigger the watchdog timer
  IWDG_ReloadCounter();
}


/** Perform a system reset
************************************************************************************/
void wdog_shoot_f(void)
{
	NVIC_SystemReset();
}


/**  Disable the watchdog
*************************************************************************************/
void wdog_disable_f(void)
{

}


