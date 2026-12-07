#include "cmsis_os2.h"    
#ifndef __joystick_H
#define __joystick_H
	int Init_joy (void);  
	int Init_joy_test(void);
	typedef struct{
		uint8_t LARGA;
		char    Gesto; // U (UP//arriba) D(DOWN abajo) L(LEFT izquierda) R(RIGHT derecha) C(CENTER centro)
	} MSGQUEUE_joystick_t;
#endif