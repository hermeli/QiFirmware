/************************************************************************************/
/*!\file
  <!----------------------------------------------------------------------------------

       (c) Copyright        Kaba AG, R&D Electronics, CH-8620 Wetzikon

  ----------------------------------------------------------------------------------->

  - Project           : Bachtel
  - Subsystem         : LLD
  - Functional Block  : Watchdog
  - Module            : WDOG

  Watchdog driver

  <!--SVN Info----------------------------------------------------------------------->
  $HeadURL: http://development.ksw:8080/svn/KswHardware/Produktionsmittel/Qi/Firmware/src/drv/lld_wdog.h $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $
*/
/************************************************************************************/
#ifndef _LLD_WDOG_
#define _LLD_WDOG_
#include <stdint.h>
#include <stdbool.h>

/************************************************************************************/
/*!
  Initialises the watchdog. After calling this function, the watchdog is active.

  \warning
  After a system reset the Watchdog stays enabled. The applications software should
  always clear the Watchdog System Reset Flag (WDRF) and the WDE control bit in the
  initialisation routine, even if the Watchdog is not in use.
*/
/************************************************************************************/
void wdog_init_f(void);

/************************************************************************************/
/*!
  Feeds the watchdog. The watchdog has to be fed at least every 10s 
*/
/************************************************************************************/
void wdog_feed_f(void);

/************************************************************************************/
/*!
  Shoots the watchdog, this leads to a system reset
*/
/************************************************************************************/
void wdog_shoot_f(void);

/************************************************************************************/
/*!
  Disables the watchdog
*/
/************************************************************************************/
void wdog_disable_f(void);

#endif /* _LLD_WDOG_ */
