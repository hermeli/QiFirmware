/************************************************************************************/
/*!\file
  <!----------------------------------------------------------------------------------

       (c) Copyright        Kaba AG, R&D Electronics, CH-8620 Wetzikon

  ----------------------------------------------------------------------------------->

  - Project           : Bachtel
  - Subsystem         : LLD
  - Functional Block  : Port Access
  - Module            : PORT

  Handles the uP-Ports which can not be assigned to other modules

  <!--SVN Info----------------------------------------------------------------------->
  $HeadURL: http://development.ksw:8080/svn/KswHardware/Produktionsmittel/Qi/Firmware/src/drv/lld_port.c $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $

*/
/************************************************************************************/

#include <stdint.h>
#include <intrinsics.h>
#include "stm32l1xx.h"
#include "lld_port.h"


// Function Prototypes
static void set_relay_f(void);


// Static Module Variables
//! relay state
static uint8_t mod_relay_state = 0;

#define IO_PORT_REx   GPIOA
#define IO_RE1        GPIO_Pin_7
#define IO_RE2        GPIO_Pin_6
#define IO_RE3        GPIO_Pin_5
#define IO_RE4        GPIO_Pin_4
#define IO_RE5        GPIO_Pin_3
#define IO_RE0        GPIO_Pin_15        // bastel aufbau mit Mechatronik funktionsmuster
#define IO_RE_ALL  (IO_RE0 | IO_RE1 | IO_RE2 | IO_RE3 | IO_RE4 | IO_RE5)
/*!
	Port init
**************************************************************************************************/
void port_init_f(void)
{
	// init relay gpio port
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
  GPIO_SetBits(IO_PORT_REx, IO_RE_ALL);
  GPIO_InitTypeDef sout = {
            .GPIO_Pin =  IO_RE_ALL,
            .GPIO_Mode = GPIO_Mode_OUT,
            .GPIO_OType = GPIO_OType_PP,
            .GPIO_PuPd  = GPIO_PuPd_NOPULL,
            .GPIO_Speed = GPIO_Speed_400KHz
  };
  GPIO_Init(IO_PORT_REx, &sout);

	port_set_relais_f(0);
}



/*!
  Port Task
**************************************************************************************************/
void port_task_f(void)
{
	// debouncing and such stuff
}



/*!
  Set relays

  \param  sel     [0..31|255]  where 0 switch all off, 31 switch all on
**************************************************************************************************/
void port_set_relais_f(uint8_t sel)
{
  mod_relay_state = sel;
  set_relay_f();
}


/*!
  Get current relay state

  \return   [0..31|255] where 0 switch all off, 7 selectes the field strength circuit
**************************************************************************************************/
uint8_t port_get_relais_f(void)
{
  return mod_relay_state;
}




/*!
Set all relay in accordance to #mod_relay_state.

  \return   -
**************************************************************************************************/
static void set_relay_f(void)
{
  uint16_t value = 0;

  value |= (mod_relay_state & (1<<0)) ? IO_RE1 : 0;
  value |= (mod_relay_state & (1<<1)) ? IO_RE2 : 0;
  value |= (mod_relay_state & (1<<2)) ? IO_RE3 : 0;
  value |= (mod_relay_state & (1<<3)) ? IO_RE4 : 0;
  value |= (mod_relay_state & (1<<4)) ? IO_RE5 : 0;
  // special case
  value |= (mod_relay_state & (1<<7)) ? IO_RE0 : 0;

  uint16_t p = GPIO_ReadOutputData(IO_PORT_REx);
  GPIO_Write(IO_PORT_REx, p & (~IO_RE_ALL) | value);
}

