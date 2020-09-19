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

  <!--VSS Info----------------------------------------------------------------------->
  $Workfile: lld_port.h $
  $Revision: 15252 $
  $Date: 2019-09-19 10:04:40 +0200 (Do, 19. Sep 2019) $
  $Author: scs $

*/
/************************************************************************************/
#ifndef _LLD_COM_
#define _LLD_COM_

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C"
{
#endif

/************************************************************************************/
/*!
  Initialise communication interface
*/
/************************************************************************************/
void com_init_f(void);
void com_looptest_f(void);

bool com_send_f(unsigned char* tosend, size_t len);
void com_recv_f(void);
void com_async_response();

/************************************************************************************/
/*!
  still not used
*/
/************************************************************************************/
bool com_get_f(uint8_t *buffer_p, uint8_t *nb_p);


/************************************************************************************/
/*!
  \brief send data stream

  \param buffer_p   pointer to data to send
  \param nb         number of data bytes
*/
/************************************************************************************/
bool com_put_f(uint8_t const *buffer_p, uint16_t nb);



/************************************************************************************/
/*!
  \brief send character

  \param chr   a character
*/
/************************************************************************************/
void com_putchar_f(uint8_t chr);

#if defined(__cplusplus)
}
#endif


#endif /* _LLD_COM_ */
