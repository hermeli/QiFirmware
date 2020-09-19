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

  <!--To Do List--------------------------------------------------------------------->
  <!--\todo -->

  <!--VSS Info----------------------------------------------------------------------->
  $Workfile: lld_timer.h $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $

*/
/************************************************************************************/
#ifndef _LLD_TIMER_
#define _LLD_TIMER_


/*** Imported external Objects ******************************************************/
/************************************************************************************/

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C"
{
#endif


/*** Exported Objects ***************************************************************/
/************************************************************************************/

/*** Types **************************************************************************/

/*! enumeration of the timer id's */
typedef enum
{
  TIMER_ID_TICK,
  TIMER_ID_NB
} timer_id_t;


/************************************************************************************/
/*!
  Prototype for a callback when the timer elapsed. The content of this callback
  function has to be as slim as possible since the call is done in an interrupt
  routine.

  \param id       ID of the elapsed timer
*/
/************************************************************************************/
typedef void (*timer_trigger_fp_t)(timer_id_t id);



/*** Variables **********************************************************************/



/*** Functions **********************************************************************/

/************************************************************************************/
/*
  Timer Initialization
*/
/************************************************************************************/
void timer_init_f(void);


/************************************************************************************/
/*!
  Starts a timer for a given function.

  \param id         Id of the timer
  \param duration   Duration in ms of the timer (with a reasonable tolerance since the
                    resolution of the timer below might be in the range of up to
                    50ms).
  \param handler_fp Callback function called when the timer finished, NULL when not
                    used

*/
/************************************************************************************/
void timer_start_f(timer_id_t           id,
                   uint_fast16_t        duration,
                   timer_trigger_fp_t   trigger_fp);


/************************************************************************************/
/*!
  Stop a timer for a given function.

  \param id         Id of the timer
*/
/************************************************************************************/
void timer_stop_f(timer_id_t id);


/************************************************************************************/
/*!
  Is a timer running?

  \param id         Id of the timer

  \return
  true if the timer is still running, otherwise false.
*/
/************************************************************************************/
bool timer_running_f(timer_id_t id);


#if defined(__cplusplus)
}
#endif

/************************************************************************************/
#endif /* _LLD_TIMER_ */

