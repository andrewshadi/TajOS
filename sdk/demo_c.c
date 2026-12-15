#include "tajos.h"
void _start(void){static const char msg[]="Hello from a standalone C program!\n";tj_text(msg,sizeof msg-1);tj_print(42);tj_exit();}
