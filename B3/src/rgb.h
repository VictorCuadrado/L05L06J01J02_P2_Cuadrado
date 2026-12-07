#include "cmsis_os2.h"    
#ifndef __rgb_H
#define __rgb_H
	int Init_rgb (void);  
	int Init_rgb_test(void);
	typedef struct{
	 char led ; // R G o B
	 uint8_t modo ; // encender = 1 apagar =0 parapadear=3
	} MSGQUEUE_RGB_t;
#endif