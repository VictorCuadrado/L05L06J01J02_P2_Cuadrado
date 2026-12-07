#include "cmsis_os2.h"                          // CMSIS RTOS header file

 #include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "stm32f4xx_hal.h"
#include "Driver_SPI.h"
#include <string.h>
#include <stdio.h>

#include "i2c_bus.h"
#include "mod_LCD.h"
#include "com.h"
#include "rgb.h"
#include "joystick.h"
#include "pwm.h"

osThreadId_t tid_Th_Principal;                        // thread id
void Th_Principal (void *argument);                   // thread function

/*---------------------Funciones de los modos------------------*/
void mod_reposo(void);
void mod_medida(uint8_t vista);
void mod_conf(void);
void selector_mod(void);
void Timer_bip_Callback(void *arg);
//Variables de hilo principal
//modos y vistas 
uint8_t modo=0 , modoant=-1, vista=1, sel=0, sel_ant=-1;
// Variables temporales de conf
uint8_t horas_temp=0, minutos_temp=0, segundos_temp=0,tem=0;
//timers principal
osTimerId_t tim_bip;
/*------------------------MODULOS------------------------------*/

/*---------I2C--------*/
extern osMessageQueueId_t I2C_MsgQueue;
extern osMessageQueueId_t I2C__sal_MsgQueue;
//variables
double Vmax, Vmin, Imax, Imin, Potencia, Temp, I, V;
MSGQUEUE_I2C mensajes_i2c;

/*------JoyStick-----*/
extern osMessageQueueId_t joy_MsgQueue;
//variables
uint8_t pulsacionLarga;       // -> 0, pulsacion corta; 1, pulsacion larga

/*--------RGB-------*/
extern osMessageQueueId_t RGB_MsgQueue;
//variables
MSGQUEUE_RGB_t leds;

/*------Clock-------*/
//variables
extern int8_t  segundos;
extern int8_t minutos;
extern int8_t horas;
/*--------LCD-------*/
extern osMessageQueueId_t LCD_MsgQueue;
//variables
MSGQUEUE_LCD_t mensage_LCD;
/*--------PWM-------*/
extern osMessageQueueId_t pwm_MsgQueue;
/*------COM_PC------*/
extern osMessageQueueId_t com_MsgQueue;
MSGQUEUE_com_t mensaje_com;


int Init_Th_Principal (void) {
 
  
  const osThreadAttr_t attr = { .name = "Principal" };
  tid_Th_Principal = osThreadNew(Th_Principal, NULL, &attr);
  
	tim_bip=osTimerNew(Timer_bip_Callback,osTimerPeriodic,NULL,NULL);
  if (tid_Th_Principal == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void Th_Principal (void *argument) {
  (void)argument;
	///
	// inicializar VAl maximos y minimos
		//Pedir temp
	MSGQUEUE_I2C msg={.operacion=1 ,.sensor=0x48U,.medida='T'};
	osMessageQueuePut(I2C_MsgQueue,&msg,0,osWaitForever);
	//Medir temp
	osMessageQueueGet(I2C__sal_MsgQueue,&Temp,NULL,osWaitForever);
	
	//Pedir V
	MSGQUEUE_I2C msgV={.operacion=1 ,.sensor=0x40U,.medida='V'};
	osMessageQueuePut(I2C_MsgQueue,&msgV,0,osWaitForever);
	//Medir V
	osMessageQueueGet(I2C__sal_MsgQueue,&V,NULL,osWaitForever);
	
	//Pedir I
	MSGQUEUE_I2C msgI={.operacion=1 ,.sensor=0x40U,.medida='I'};
	osMessageQueuePut(I2C_MsgQueue,&msgI,0,osWaitForever);
	//Medir V
	osMessageQueueGet(I2C__sal_MsgQueue,&I,NULL,osWaitForever);
	
	Vmax=V;
	Vmin=V;
	Imax=I;
	Imin=I;
	
	MSGQUEUE_joystick_t gesto;
	//osTimerStart(tim_principal_menu,1000);
	MSGQUEUE_pwm bip={.duracion=500, .tono=500};
  while (1) {    
		osMessageQueueGet(joy_MsgQueue,&gesto,NULL,1000);
		if(gesto.Gesto !='N'){
			osMessageQueuePut(pwm_MsgQueue,&bip,NULL,1000);
		}
		if(gesto.Gesto=='C' && gesto.LARGA==1 && modo==0){
			modo=1;
			vista=1;
		}else if(gesto.Gesto=='C' && gesto.LARGA==1 && modo==1){
			modo=2;
			segundos_temp=0;
			minutos_temp=0;
			horas_temp=0;
			sel=0;
			tem=0;
		}else if(gesto.Gesto=='C' && gesto.LARGA==1 && modo==2){
			modo=0;
			segundos_temp=0;
			minutos_temp=0;
			horas_temp=0;
			sel=0;
			tem=0;
		}else if(gesto.LARGA==0 && modo==1){
			switch(gesto.Gesto){
				case 'R':
					if(vista==3){
						vista=1;
					}else{
						vista++;
					}
					break;
				case 'L':
					if(vista==1){
						vista=3;
					}else{
						vista--;
					}
					break;
				case 'U':
					Imax=0;
					Imin=0;
					break;
				case 'D':
					Vmax=0;
					Vmin=0;
					break;
			}
		}else if(gesto.LARGA==0 && modo==2){
			switch(gesto.Gesto){
				case 'R':
					if(sel==2){
						sel=0;
					}else{
						sel++;
					}
					if(sel==0) tem=horas_temp;
					if(sel==1) tem=minutos_temp;
					if(sel==2) tem=segundos_temp;
					break;
				case 'L':
					if(sel==0){
						sel=2;
					}else{
						sel--;
					}
					if(sel==0) tem=horas_temp;
					if(sel==1) tem=minutos_temp;
					if(sel==2) tem=segundos_temp;
					break;
				case 'U':
					if(sel==0){
						if(tem>=23){
							tem=0;
						}else{
							tem++;
						}
						horas_temp=tem;
					}else{
						if(tem>=59){
							tem=0;
						}else{
							tem++;
						}
						if(sel==1) minutos_temp=tem;
						if(sel==2) segundos_temp=tem;
					}
					break;
				case 'D':
					if(sel==0){
						if(tem==0){
							tem=23;
						}else{
							tem--;
						}
						horas_temp=tem;
					}else{
						if(tem==0){
							tem=59;
						}else{
							tem--;
						}
						if(sel==1) minutos_temp=tem;
						if(sel==2) segundos_temp=tem;
					}
					break;
				case 'C':
					segundos=segundos_temp;
					minutos=minutos_temp;
					horas=horas_temp;
					break;

			}
		}
    //osDelay(1000);
		selector_mod();
		gesto.Gesto='N';
		gesto.LARGA='2';
  }
}


/*----------------MODOS---------------*/
void mod_reposo(void){

	
	//Pedir temp
	MSGQUEUE_I2C msg={.operacion=1 ,.sensor=0x48U,.medida='T'};
	osMessageQueuePut(I2C_MsgQueue,&msg,0,osWaitForever);
	//Medir temp
	osMessageQueueGet(I2C__sal_MsgQueue,&Temp,NULL,osWaitForever);
	
	//Inprimir por LCD
	snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "SBM 2026  T%.1f C",Temp);
	mensage_LCD.linea = 1;
	osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
	
	snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "%02d:%02d:%02d",horas,minutos,segundos);
	mensage_LCD.linea = 2;
	osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
}
void mod_medida(uint8_t vista_mod){
	//Pedir temp
	MSGQUEUE_I2C msg={.operacion=1 ,.sensor=0x48U,.medida='T'};
	osMessageQueuePut(I2C_MsgQueue,&msg,0,osWaitForever);
	//Medir temp
	osMessageQueueGet(I2C__sal_MsgQueue,&Temp,NULL,osWaitForever);
	
	//Pedir V
	MSGQUEUE_I2C msgV={.operacion=1 ,.sensor=0x40U,.medida='V'};
	osMessageQueuePut(I2C_MsgQueue,&msgV,0,osWaitForever);
	//Medir V
	osMessageQueueGet(I2C__sal_MsgQueue,&V,NULL,osWaitForever);
	
	//Pedir I
	MSGQUEUE_I2C msgI={.operacion=1 ,.sensor=0x40U,.medida='I'};
	osMessageQueuePut(I2C_MsgQueue,&msgI,0,osWaitForever);
	//Medir V
	osMessageQueueGet(I2C__sal_MsgQueue,&I,NULL,osWaitForever);
	
	//ver MAXIMOS y minimos
	// V
	if(V>Vmax){ //Vmax
		Vmax=V;
	}
		if(V<Vmin){ //Vmin
		Vmin=V;
	}
	//I
		if(I>Imax){ //Imax
		Imax=I;
	}
		if(I<Imin){ //Imin
		Imin=I;
	}
	
	//inprimir LCD
	//linea 1
	snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "%02d:%02d:%02d  T: %.1fC",horas,minutos,segundos,Temp);
	mensage_LCD.linea = 1;
	osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
	//linea2
	switch(vista){
		case 1:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "I:%.2f mA  V:%.2f V",I*100,V);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
		case 2:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "Imax:%.2f mA  Imin:%.2f mA",Imax*100,Imin*100);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
		case 3:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "Vmax:%.2f V  Vmin:%.2f V",Vmax,Vmin);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
	//inprimir com
		snprintf(mensaje_com.mensaje, sizeof(MSGQUEUE_LCD_t), "%02d:%02d:%02d-->I:%.1f mA V:%.1f V/n/r",horas,minutos,segundos,I,V);
		osMessageQueuePut(com_MsgQueue, &mensaje_com, NULL, osWaitForever);
		
	}

}
void mod_conf(void){
	//reiniciar tem para segundos y minutos
	/*
	if(sel==0 && tem>=23){
		tem=0;
	}else if(tem>=59){
		tem=0;
	}
	
	if(sel != sel_ant){
		if(sel==0){
			horas_temp=tem;
			sel_ant=0;
		}
		if(sel==1){
			minutos_temp=tem;
			sel_ant=1;
		}
		if(sel==2){
			segundos_temp=tem;
			sel_ant=2;
		}
		
	}
	*/
	//inprimir LCD
	//linea 1
	snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf), "PROGRAMAR HORA");
	mensage_LCD.linea = 1;
	osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
	//Linea 2
	switch(sel){
		case 0:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf),"    %02d:%02d:%02d",tem,minutos_temp,segundos_temp);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
		case 1:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf),"    %02d:%02d:%02d",horas_temp,tem,segundos_temp);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
		case 2:
			snprintf((char*)mensage_LCD.Buf, sizeof(mensage_LCD.Buf),"    %02d:%02d:%02d",horas_temp,minutos_temp,tem);
			mensage_LCD.linea = 2;
			osMessageQueuePut(LCD_MsgQueue, &mensage_LCD, NULL, osWaitForever);
			break;
	}

}

void selector_mod(void){
	switch(modo){
		case 0:
			mod_reposo();
			if(modo != modoant){
					MSGQUEUE_RGB_t led={.led='R', .modo=3 };
					osMessageQueuePut(RGB_MsgQueue	,&led,0,osWaitForever);
					modoant=modo;
			}
			break;
		case 1:
			mod_medida(vista);
			if(modo != modoant){
					MSGQUEUE_RGB_t led={.led='G', .modo=3 };
					osMessageQueuePut(RGB_MsgQueue	,&led,0,osWaitForever);
					modoant=modo;
			}
			break;
		case 2:
			mod_conf();
			if(modo != modoant){
					MSGQUEUE_RGB_t led={.led='B', .modo=3 };
					osMessageQueuePut(RGB_MsgQueue	,&led,0,osWaitForever);
					modoant=modo;
			}
			break;
			
	}
}

void Timer_bip_Callback(void *arg){
	(void)arg;
	selector_mod();
}