#include "cmsis_os2.h"   
#ifndef __pwm_H
#define __pwm_H
	int Init_pwm (void);  
	int Init_pwm_test(void);
	typedef struct{
	 uint16_t tono;   //en Hz
	 uint16_t duracion;  // en periodos
	} MSGQUEUE_pwm;
#endif