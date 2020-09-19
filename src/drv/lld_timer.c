/************************************************************************************/
/*!\file
  <!----------------------------------------------------------------------------------

       (c) Copyright        Kaba AG, R&D Electronics, CH-8620 Wetzikon

  ----------------------------------------------------------------------------------->

  - Project           : Bachtel
  - Subsystem         : LLD
  - Functional Block  : Timer Driver
  - Module            : LLD_TIMER

  This module offers a shared HW timer with given resolution to upper modules.

  This timer uses the HW timer 2 and shares it.

  <!--SVN Info----------------------------------------------------------------------->
  $HeadURL: http://development.ksw:8080/svn/KswHardware/Produktionsmittel/Qi/Firmware/src/drv/lld_timer.c $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $
*/
/************************************************************************************/

#include <stdint.h>
#include <stddef.h>
#include "stm32l1xx.h"

#include "lld_timer.h"


#define RESOLUTION   1


//----- Types -----
//! Timer data
typedef struct
{
  /* duration of the timer (0 -> timer stopped) */
  uint_least16_t           duration;

  /* counter of elapsed time */
  uint_least16_t           elapsed;

  /* trigger function */
  timer_trigger_fp_t       trigger_fp;
} timer_data_t;


//----- Variables -----
//! Timer data array
static timer_data_t mod_timer_data_a[TIMER_ID_NB];

//! True if timer started
static bool mod_started_b;


//----- Function Prototypes -----
static uint_least16_t count_timer_f(void);


/** Count running timers.

  \return number of currently running timers
***************************************************************************************************/
static uint_least16_t count_timer_f(void)
{
  uint_fast8_t id;
  uint_fast8_t count = 0;

  /* count running timers */
  for (id = 0; id < TIMER_ID_NB; id++)
  {
    if (mod_timer_data_a[id].duration != 0)
    {
      count++;
    }
  }

  /* return number of running timers */
  return (count);
}


/** Interrupts
***************************************************************************************************/
void SysTick_Handler(void);
void SysTick_Handler(void)
{
  uint_fast8_t id;

  if(mod_started_b)
  {
    /* update timer system */
    for (id = 0; id < TIMER_ID_NB; id++)
    {
      /* timer running ? */
      if (mod_timer_data_a[id].duration != 0)
      {
        /* increase elapsed time */
        mod_timer_data_a[id].elapsed += RESOLUTION;

        /* timer elapsed ? */
        if (mod_timer_data_a[id].elapsed >= mod_timer_data_a[id].duration)
        {
          /* stop timer */
          timer_stop_f((timer_id_t)id);

          /* call timer elapsed functions */
          if (mod_timer_data_a[id].trigger_fp != NULL)
          {
            mod_timer_data_a[id].trigger_fp((timer_id_t)id);
          }
        }
      }
    }
  }
}


/** Timer Initialization
***************************************************************************************************/
void timer_init_f(void)
{
  uint_least8_t id;

  /* init timer system */
  mod_started_b = false;
  for (id = 0; id < TIMER_ID_NB; id++)
  {
    mod_timer_data_a[id].duration = 0;
  }

  RCC_ClocksTypeDef RCC_Clocks;
  RCC_GetClocksFreq(&RCC_Clocks);

  // 1/1000 of a second = 1ms
  SysTick_Config(RCC_Clocks.HCLK_Frequency / 1000);
}


/** Starts a timer for a given function
***************************************************************************************************/
void timer_start_f(timer_id_t           id,
                   uint_fast16_t        duration,
                   timer_trigger_fp_t   trigger_fp)
{
  /* (re)start timer */
  mod_timer_data_a[id].duration    = duration;
  mod_timer_data_a[id].trigger_fp  = trigger_fp;
  mod_timer_data_a[id].elapsed     = 0;
  // enable timer interrupt 0


  /* timer must be started ? */
  if (!mod_started_b)
  {
    /* Start Timer */
    mod_started_b = true;
  }
}


/** Stop a timer for a given function.
***************************************************************************************************/
void timer_stop_f(timer_id_t id)
{
  // disable timer interrupt 0
  /* stop timer */
  mod_timer_data_a[id].duration = 0;

  /* timer must be stopped ? */
  if ((mod_started_b) && (count_timer_f() == 0))
  {
    /* stop timer */

    /* timer stopped */
    mod_started_b = false;
  }
}


/** Is a timer running?
***************************************************************************************************/
bool timer_running_f(timer_id_t id)
{
  return (mod_timer_data_a[id].duration != 0);
}
