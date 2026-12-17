#include "cmsis_os2.h"                          // CMSIS RTOS header file

#ifndef __i2c_bus_H
#define __i2c_bus_H
	int Init_Th_I2C (void);  
	int Init_I2C_test(void);
	typedef enum{
		I2C_W = 0,
		I2C_R = 1
	}I2C_op;

	typedef enum{
		INA = 0x40U,
		LM = 0x48U
	}I2C_Sensor;



	typedef struct{
		I2C_op operacion;   //Read (R) or Write (W)
		I2C_Sensor sensor;  //Which sensor we are gonna use
		uint8_t registro;    //Direction to the register
		uint16_t dato;      //Data to write // Data to recover
		char medida;				// measure V or A
	}MSGQUEUE_I2C;
#endif