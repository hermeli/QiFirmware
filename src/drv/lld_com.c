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
  $Revision: 15267 $
  $Date: 2019-09-30 15:08:01 +0200 (Mo, 30. Sep 2019) $
  $Author: scs $

*/
/************************************************************************************/

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <intrinsics.h>
#include "hw_config.h"
#include "sys_config.h"
#include "usb_lib.h"
#include "usb_desc.h"
#include "usb_pwr.h"
#include "stm32_it.h"
#include "stm32l1xx.h"
#include "lld_com.h"

// usb buffers
extern __IO uint8_t Receive_Buffer[64];
extern __IO uint32_t Receive_length ;
extern __IO uint32_t length ;
uint8_t Send_Buffer[64];
volatile bool packet_sent_b = true;
volatile bool packet_receive_b = true;


  #define ATOMIC_F(code)  {\
  	__istate_t _t=__get_interrupt_state();\
  	__disable_interrupt();\
  	code;\
  	__set_interrupt_state(_t);}\



/* Types ****************************************************************************/
typedef struct uart_buffer
{
  uint8_t idx;    //!< current position, only changed by isr routine
  uint8_t end;    //!< end marks the position, which has no more data
  uint8_t buffer_a[64];  //!< the buffer
} uart_buffer_t;


/* Modals ***************************************************************************/
//! transmit buffer
static volatile uart_buffer_t tx_buffer = {0, 0};

//! receive buffer
static volatile uart_buffer_t rx_buffer = {0, 0};

//! received commands
static uint8_t stack_idx = 0;
static uint8_t stack_end = 0;
static uart_buffer_t rx_data_stack_a[4];

/*** Function Prototypes ************************************************************/
static void rx_interrupt_i(uint8_t data);
static void tx_interrupt_i(void);


/************************************************************************************
  Initialise communication interface
*/
void com_init_f(void)
{
  /* init variables */
  Set_USBClock();
  USB_Interrupts_Config();
  USB_Init();
}


void com_looptest_f(void)
{
  if (bDeviceState == CONFIGURED)
  {
    CDC_Receive_DATA();
    // Check to see if we have data yet
    if (Receive_length  != 0)
    {
      if (packet_sent_b)
        CDC_Send_DATA ((unsigned char*)Receive_Buffer,Receive_length);
      Receive_length = 0;
    }
  }
}

/**************************************************************************************************

*/
bool com_send_f(unsigned char* tosend, size_t len)
{
  if (bDeviceState == CONFIGURED && packet_sent_b)
  {
    CDC_Send_DATA ((unsigned char*)tosend, len);
    return true;
  }
  return false;
}


extern void config_offset_calibration(bool calibrate);


/**************************************************************************************************

*/
void com_recv_f(void)
{
  if (bDeviceState == CONFIGURED)
  {
    CDC_Receive_DATA();
    // Check to see if we have data yet
    if (Receive_length  != 0)
    {
      if(strncmp((char*)Receive_Buffer, "IDN*", 4) == 0)
      {
        #define IDN_ANSWER "IDN={\"HW\":\"RevA.1\",\"FW\"=\"4\"}\r\n"
        com_send_f(IDN_ANSWER, sizeof IDN_ANSWER - 1);
      }

      else if(strncmp((char*)Receive_Buffer, "SYS?", 4) == 0)
      {
        char buffer[sizeof sys_config + 4];

        strcpy(buffer, "SYS=");
        memcpy(buffer + 4, &sys_config, sizeof sys_config);
        // replace adc_zero_offset by the real measured value
        memcpy(buffer + 4 + offsetof(sys_config_t, adc_zero_offset), &sc_adc_zero_offset, sizeof sc_adc_zero_offset);
        com_send_f(buffer, sizeof buffer);
      }

      // the length is not that clear. at the end there is a newline and maybe also a carrige return
      else if(Receive_length >= 4 + sizeof sys_config && strncmp((char*)Receive_Buffer, "SYS=", 4) == 0)
      {
        eeprom_write_f((uint32_t*)&sys_config, (uint32_t*)(Receive_Buffer+4), sizeof sys_config);
        #define SYS_RESP  "SYS<\r\n"
        com_send_f(SYS_RESP, sizeof SYS_RESP - 1);
      }

      else if(Receive_length >= 4+1 && strncmp((char*)Receive_Buffer, "OCA=", 4) == 0)
      {
        config_offset_calibration(((char*)Receive_Buffer)[4] == '0' ? false : true);
        #define OCA_RESP  "OCA<\r\n"
        com_send_f(OCA_RESP, sizeof OCA_RESP - 1);
      }

      else if(strncmp((char*)Receive_Buffer, "OCA?", 4) == 0)
      {
        config_offset_calibration(true);
      }

      Receive_length = 0;
    }
  }
}



extern bool offset_calibration_finished;
extern uint32_t offset_calibration_value;
extern uint32_t offset_calibration_reload;

/**************************************************************************************************

*/
void com_async_response()
{
  if(offset_calibration_finished)
  {
    offset_calibration_finished = false;
    config_offset_calibration(false);


    char buffer[4 + 4];
    strcpy(buffer, "OCA=");
    sc_adc_zero_offset = (float)offset_calibration_value / (float)offset_calibration_reload;    // variable
    memcpy(buffer+4, &sc_adc_zero_offset, sizeof (float));
    com_send_f( buffer, sizeof buffer);
  }
}



/************************************************************************************/
/*!
  \brief receive command

  \param buffer_p   [out] pointer to data buffer
  \param nb_p       [out] number of data bytes read

  \retval true      command received
  \retval false     no command
*/
/************************************************************************************/
bool com_get_f(uint8_t *buffer_p, uint8_t *nb_p)
{
  if (bDeviceState == CONFIGURED)
  {
  	CDC_Receive_DATA();
    // Check to see if we have data yet
    if (Receive_length  != 0)
    {
      uint_fast8_t i = 0;
      bool loop = true;
      while(loop)
      {
        rx_interrupt_i( Receive_Buffer[i] );

        ATOMIC_F(
          if (++i >= Receive_length) {
                  Receive_length = 0;
                  loop = false;
                  });
      }
    }
  }
	tx_interrupt_i();

  uint8_t data;
  if (stack_idx == stack_end)
		return false;

  for (data = 0; data < rx_data_stack_a[stack_idx].end; data++)
  {
    *(buffer_p++) = rx_data_stack_a[stack_idx].buffer_a[data];
  }
  *nb_p = data;

  if( ++stack_idx >= (sizeof rx_data_stack_a/ sizeof *rx_data_stack_a) )
  {
    stack_idx = 0;
  }
  return true;
}


/************************************************************************************/
/*!
  \brief send data stream

  \param buffer_p   pointer to data to send
  \param nb         number of data bytes
*/
/************************************************************************************/
bool com_put_f(uint8_t const *buffer_p, uint16_t nb)
{
  // copy the buffer data into ring buffer of communication queue
  uint16_t i;
  uint16_t nb2;
  uint16_t diff;

  while(nb > 0)
  {
    if (nb >= sizeof(tx_buffer.buffer_a))
    {
      nb2 = sizeof(tx_buffer.buffer_a) - 1;
    }
    else
    {
      nb2 = nb;
    }
    nb -= nb2;
    i = nb2;

    do
    {
      // make sure there is space to copy
      diff = tx_buffer.end - tx_buffer.idx;
      if (diff > sizeof(tx_buffer.buffer_a))
      {
        diff += sizeof(tx_buffer.buffer_a);
      }
    }
    while( sizeof(tx_buffer.buffer_a) - diff <= nb2);


    while( i > 0 )
    {
      i--;
      tx_buffer.buffer_a[(tx_buffer.end + i) % sizeof tx_buffer.buffer_a] = buffer_p[i];
    }

    //ATOMIC_F (
    tx_buffer.end = (tx_buffer.end + nb2) % sizeof tx_buffer.buffer_a;
    // this will start the byte sending process
    tx_interrupt_i();
    //);

    buffer_p += nb2;
  }
  return true;
}


/************************************************************************************/
/*!
  \brief send character

  \param chr   a character
*/
/************************************************************************************/
void com_putchar_f(uint8_t chr)
{
  tx_buffer.buffer_a[(tx_buffer.end + 1) & 0xFF] = chr;

  //ATOMIC_F (
  tx_buffer.end++;
  // this will start the byte sending process
  tx_interrupt_i();
  //);
}



/*! uart transmit interrupt routine

*************************************************************************************/
static void tx_interrupt_i(void)
{
	static unsigned char usb_send_buffer[sizeof tx_buffer.buffer_a];
	static unsigned char *pos = usb_send_buffer;

	if (bDeviceState == CONFIGURED )
	{
		// wait until send buffer is not empty/sent
		while (bDeviceState == CONFIGURED && !packet_sent_b);
		packet_sent_b = true;

		while( tx_buffer.idx != tx_buffer.end )
		{
			// not end of buffer -> fill usb buffer
			*pos = tx_buffer.buffer_a[tx_buffer.idx++];
			pos++;

			// wrap arround?
			if (tx_buffer.idx >= sizeof(tx_buffer.buffer_a))
				tx_buffer.idx = 0;
		}


		// usb send
		if (usb_send_buffer != pos)
		{
			CDC_Send_DATA (usb_send_buffer, pos - usb_send_buffer);
			pos = usb_send_buffer;
		}
	}
}


/*! uart receive interrupt routine

*************************************************************************************/
static void rx_interrupt_i(uint8_t data)
{
  rx_buffer.buffer_a[rx_buffer.idx++] = data;

  if (data == '\n')
  {
    if (stack_end >= (sizeof(rx_data_stack_a)/sizeof(*rx_data_stack_a)))
    {
      // is stack full? remove the last one
      stack_end = 0;
    }

    // got new line, copy data to stack
    for (data = 0; data < rx_buffer.idx; data++)
    {
      rx_data_stack_a[stack_end].buffer_a[data] =  rx_buffer.buffer_a[data];
    }
    rx_data_stack_a[stack_end].end = data;
    if(++stack_end >= (sizeof rx_data_stack_a/ sizeof *rx_data_stack_a) )
    {
      stack_end = 0;
    }

    if (stack_idx == stack_end)
    {
      // stack full? remove the oldest entry
      stack_idx = stack_end + 1;
    }

    rx_buffer.idx = 0;
  }

  else if(rx_buffer.idx >= sizeof rx_buffer.buffer_a)
  {
    // stack is full, just replace the last character
    rx_buffer.idx = sizeof rx_buffer.buffer_a - 1;
  }

}
