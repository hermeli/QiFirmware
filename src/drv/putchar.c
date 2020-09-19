/*              PUTCHAR.C

   The ANSI "putchar" function.

   The putchar function writes the character c to the
   output-stream pointed to by stream.
   The function returns the character written. If an writing
   error  occurs the putchar shall return EOF.

   $Revision: 8484 $

   Copyright 1986 - 1999 IAR Systems. All rights reserved.
*/


#include <stdio.h>
#include "../lld_com.h"

int putchar(int ch)
{
/*
        put your own putchar-function here
*/
  com_putchar_f((uint8_t) ch);
  return ch;
}
