"ICSPswitch - Command Set\r\n"\
"\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"Description           To Send                  Reply\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"Identification        IDN*[<CR>]<LF>           >IDN <my name>:Rev A<LF>\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"Help                  HELP[<CR>]<LF>           >HELP<LF><help text>\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"Select Relay          SEL <0..255>[<CR>]<LF>   >SEL <0..31><LF>\r\n"\
"\r\n"\
"0      => Relay All-Off\r\n"\
"1      => Relay 1\r\n"\
"3      => Relay 1+2\r\n"\
"7      => Relay 1+2+3\r\n"\
"15     => Relay 1+2+3+4\r\n"\
"31     => Relay 1+2+3+4+5\r\n"\
"128    => Reley 0 (Demo PCB)\r\n"\
"255    => Relays All-On\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"Get Current Relay     SEL?[<CR>]<LF>           >SEL <0..31><LF>\r\n"\
"--------------------+------------------------+-------------------------+\r\n"\
"\r\n"\
"\r\n"\
"Status Prefix Of Each Reply:\r\n"\
">   OK\r\n"\
"?   Parameter Error\r\n"\
"!   General Error\r\n"\
"\r\n"
