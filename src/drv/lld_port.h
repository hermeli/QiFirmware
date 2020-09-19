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
  $HeadURL: http://development.ksw:8080/svn/KswHardware/Produktionsmittel/Qi/Firmware/src/drv/lld_port.h $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $

*/
/************************************************************************************/
#ifndef _LLD_PORT_H
#define _LLD_PORT_H

#include <stdbool.h>
#include <stdint.h>

void port_init_f(void);
void port_task_f(void);

void port_set_relais_f(uint8_t sel);
uint8_t port_get_relais_f(void);


#endif /* _LLD_PORT_H */
