/************************************************************************************/
/*!\file
  <!----------------------------------------------------------------------------------

       (c) Copyright        Kaba AG, R&D Electronics, CH-8620 Wetzikon

  ----------------------------------------------------------------------------------->

  - Project           : Bachtel
  - Subsystem         : LLD
  - Functional Block  : Communication Access
  - Module            : COM

  Handles the uart communication

  <!--VSS Info----------------------------------------------------------------------->
  $Workfile: lld_port.c $
  $Revision: 8484 $
  $Date: 2015-02-02 14:35:32 +0100 (Mo, 02. Feb 2015) $
  $Author: scs $

*/
/************************************************************************************/

#include <intrinsics.h>
#include <stdint.h>
#include <string.h>

//#include "portab.h"
#include "hld_com.h"
#include "lld_com.h"

#include "lld_port.h"


static char* uint16_ascii_f(uint_fast16_t value);
static uint_fast16_t ascii_uint16_f(char *value_p);


#define LITERAL_CR_F(s)   s "\r\n", (sizeof(s "\r\n")-1)
#define LITERAL_F(s)      s, (sizeof(s)-1)

#define PREFIX_OK            ">"
#define PREFIX_PARAM_FAIL    "?"
#define PREFIX_GENERAL_FAIL  "!"


//! receive buffer
static uint8_t buffer_a[64];
//! number of valid chars in #buffer_a
static uint8_t buffer_nb;


static const char help_text_s[] =
#include "txt_help.h"
;


/************************************************************************************/
/*!
  serial communication line poller and command interpreter.
*/
/************************************************************************************/
void com_task_f(void)
{
  if ( com_get_f(buffer_a, &buffer_nb) )
  {
    // got a command
    uint8_t *start_p = buffer_a, *end_p = buffer_a;

    // find first space
    while(*end_p != ' ' && *end_p != '\n')
    {
      end_p++;
      if( end_p >= buffer_a + buffer_nb )
      {
        // fail
        com_put_f( LITERAL_CR_F(PREFIX_GENERAL_FAIL "NO END MARK") );
        return;
      }
    }
    if (end_p > buffer_a && *(end_p-1) == '\r') *(end_p-1) = '\0';
    *end_p = '\0';
    end_p++;

    // check for command
    if( strcmp(start_p, "SEL") == 0 )
    {
      // "SEL <0..7>[<CR>]<LF>"
      start_p = end_p;
      port_set_relais_f( ascii_uint16_f(start_p) );

      char* p = uint16_ascii_f( port_get_relais_f() );
      com_put_f( LITERAL_F(PREFIX_OK "SEL ") );
      com_put_f( p, strlen(p) );
      com_put_f( LITERAL_CR_F() );
    }
    else if (strcmp(start_p, "SEL?") == 0 )
    {
      // "SEL?[<CR>]<LF>"
      // make sure it's the end

      char* p = uint16_ascii_f( port_get_relais_f() );
      com_put_f( LITERAL_F(PREFIX_OK "SEL ") );
      com_put_f( p, strlen(p) );
      com_put_f( LITERAL_CR_F() );
    }
		else if (strcmp(start_p, "IDN*") == 0 )
    {
      // "IDN*[<CR>]<LF>"
			#define IDN_STR "ICSPswitch:Rev A"
      com_put_f( LITERAL_F(PREFIX_OK "IDN ") );
			com_put_f( (const char *)IDN_STR, sizeof(IDN_STR)-1 );
			com_put_f( LITERAL_CR_F() );
    }
    else if (strcmp(start_p, "HELP") == 0 )
    {
      // "HELP[<CR>]<LF>"
      com_put_f( LITERAL_CR_F(PREFIX_OK "HELP") );
      com_put_f( (const char *)help_text_s, sizeof(help_text_s)-1 );
    }
    else
    {
      // fail
      com_put_f(LITERAL_CR_F(PREFIX_GENERAL_FAIL "UNKOWN COMMAND"));
      return;
    }
  }
}



/************************************************************************************/
/*!
  uint16_t to ascii string
*/
/************************************************************************************/
static char* uint16_ascii_f(uint_fast16_t value)
{
  static char s[6];
  char *p;

  s[sizeof(s) -1] = '\0';
  p = s + sizeof(s) -1;
  do
  {
    *(--p) = value % 10 + '0';
    value /= 10;
  }
  while (value > 0);
  return p;
}


/************************************************************************************/
/*!
  ascii string to uint16_t
*/
/************************************************************************************/
static uint_fast16_t ascii_uint16_f(char *value_p)
{
  uint_fast16_t i = 0;
  uint_fast16_t v;

  while (value_p != '\0')
  {
    v = *(value_p++) - '0';
    if (v > 10) break;

    i = i * 10 + v;
  }
  return i;
}