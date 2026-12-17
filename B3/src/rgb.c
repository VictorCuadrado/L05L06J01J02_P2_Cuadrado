#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "stm32f4xx_hal.h"
#include <stdlib.h> 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

osThreadId_t tid_rgb;                        // thread id
osThreadId_t tid_rgb_tets;                   // id thread de testeo
int Init_rgb (void);  
void rgb (void *argument);                   // thread function
int Init_rgb_test (void); ///threasd test init
void rgb_test (void *argument); //thread de testeo
static void blink_cb(void *argument);

GPIO_InitTypeDef led_r = { 
        .Pin = GPIO_PIN_13,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW
    };
GPIO_InitTypeDef led_g = {
        .Pin = GPIO_PIN_12,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW
    };
GPIO_InitTypeDef led_b = {
        .Pin = GPIO_PIN_11,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW
    };

		
typedef struct  {
	  GPIO_InitTypeDef pin;
		GPIO_TypeDef *port;
		int delay;
		uint8_t counter;
} mygpio_pin;

mygpio_pin pinD13;
mygpio_pin pinD12;
mygpio_pin pinD11;

osTimerId_t timer_blink;
static mygpio_pin *blink_pin;
static uint8_t blink_count;


//variable de la cola de mendsajes 
typedef struct{
 char led ; // R G o B
 uint8_t modo ; // encender = 1 apagar =0 parapadear=3
} MSGQUEUE_RGB_t;

osMessageQueueId_t RGB_MsgQueue;

int Init_rgb (void) {
  timer_blink = osTimerNew(blink_cb, osTimerPeriodic, NULL, NULL);
	if (timer_blink == NULL) {
		return(-1);
	} 
	// Initialize LEDS
  __HAL_RCC_GPIOD_CLK_ENABLE();
	pinD13.pin= led_r;
	pinD13.port=GPIOD;
	pinD13.delay=1000;
	pinD13.counter=1;
	
	pinD12.pin= led_g;
	pinD12.port=GPIOD;
	pinD12.delay=500;
	pinD12.counter=1;
	
	pinD11.pin= led_b;
	pinD11.port=GPIOD;
	pinD11.delay=300;
	pinD11.counter=1;
	
	
	//Iniciar la cola de mensajes 
	RGB_MsgQueue = osMessageQueueNew(10, sizeof(MSGQUEUE_RGB_t), NULL);
	if(RGB_MsgQueue ==NULL){
		return(-1);
	}
	
	//empezar el hilo
	tid_rgb = osThreadNew(rgb,NULL, NULL);
  if (tid_rgb == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void rgb (void *argument) {
	
	MSGQUEUE_RGB_t mensaje;
	/*Iniciar los leds */
	HAL_GPIO_Init(GPIOD, &pinD13.pin);
	HAL_GPIO_Init(GPIOD, &pinD12.pin);
	HAL_GPIO_Init(GPIOD, &pinD11.pin);
	
	/*INICIAR LEDS APAGADOS*/
	HAL_GPIO_WritePin ( GPIOD ,pinD13.pin.Pin ,GPIO_PIN_SET );
	HAL_GPIO_WritePin ( GPIOD ,pinD12.pin.Pin ,GPIO_PIN_SET );
	HAL_GPIO_WritePin ( GPIOD ,pinD11.pin.Pin ,GPIO_PIN_SET );
		
  while (1) {
		 osMessageQueueGet(RGB_MsgQueue, &mensaje, NULL, osWaitForever);
		//Parar el timer
		osTimerStop(timer_blink);
		//Iniciar Leds apagados
		HAL_GPIO_WritePin ( GPIOD ,pinD13.pin.Pin ,GPIO_PIN_SET );
		HAL_GPIO_WritePin ( GPIOD ,pinD12.pin.Pin ,GPIO_PIN_SET );
		HAL_GPIO_WritePin ( GPIOD ,pinD11.pin.Pin ,GPIO_PIN_SET );
		if(mensaje.led=='R'){
			switch (mensaje.modo){
				case 0:
					HAL_GPIO_WritePin ( GPIOD ,pinD13.pin.Pin ,GPIO_PIN_SET );
					break;
				case 1:
					HAL_GPIO_WritePin ( GPIOD , pinD13.pin.Pin,GPIO_PIN_RESET );
					break;
				case 3:
					blink_pin = &pinD13;
				  osTimerStart(timer_blink,pinD13.delay);
					break;
			}
			
		}else if(mensaje.led=='G'){
			switch (mensaje.modo){
				case 0:
					HAL_GPIO_WritePin ( GPIOD ,pinD12.pin.Pin ,GPIO_PIN_SET );
					break;
				case 1:
					HAL_GPIO_WritePin ( GPIOD , pinD12.pin.Pin,GPIO_PIN_RESET );
					break;
				case 3:
					blink_pin = &pinD12;
				  osTimerStart(timer_blink,pinD12.delay);
					break;
			}
			
		}else if(mensaje.led=='B'){
			switch (mensaje.modo){
				case 0:
					HAL_GPIO_WritePin ( GPIOD ,pinD11.pin.Pin ,GPIO_PIN_SET );
					break;
				case 1:
					HAL_GPIO_WritePin ( GPIOD , pinD11.pin.Pin,GPIO_PIN_RESET );
					break;
				case 3:
					blink_pin = &pinD11;
				  osTimerStart(timer_blink,pinD11.delay);
					break;
			}
		}
  }
}


/// THREAD de testeo
int Init_rgb_test (void) {
 

	//empezar el hilo
	tid_rgb_tets = osThreadNew(rgb_test,NULL, NULL);
  if (tid_rgb_tets == NULL) {
    return(-1);
  }
 
  return(0);
}


void rgb_test (void *argument) {
	
		
  while (1) {
    osDelay(1);
		//osThreadFlagsSet(tid_ThLCD, 0x0002U);
		//ThLCD(buffer);
		//uint32_t val1=1234;
		//float val2= 3.14159;
		MSGQUEUE_RGB_t msg1={.led='R', .modo=3 };
		//sprintf((char *)msg1.Buf,"Prueba valor1: %d",val1);
		osMessageQueuePut(RGB_MsgQueue,
                      &msg1,
                      0,
                      osWaitForever);
		osDelay(2000);
		
		MSGQUEUE_RGB_t msg2={.led='B', .modo=1 };
		//sprintf((char *)msg1.Buf,"Prueba valor1: %d",val1);
		osMessageQueuePut(RGB_MsgQueue,
                      &msg2,
                      0,
                      osWaitForever);/*
		MSGQUEUE_RGB_t msg3={.led='G', .modo=1 };
		//sprintf((char *)msg1.Buf,"Prueba valor1: %d",val1);
		osMessageQueuePut(RGB_MsgQueue,
                      &msg3,
                      0,
                      osWaitForever);
				MSGQUEUE_RGB_t msg4={.led='B', .modo=3 };
		//sprintf((char *)msg1.Buf,"Prueba valor1: %d",val1);
		osMessageQueuePut(RGB_MsgQueue,
                      &msg4,
                      0,
                      osWaitForever);
		osDelay(1000);
								MSGQUEUE_RGB_t msg5={.led='B', .modo=0 };
		//sprintf((char *)msg1.Buf,"Prueba valor1: %d",val1);
		osMessageQueuePut(RGB_MsgQueue,
                      &msg5,
                      0,
                      osWaitForever);*/
  }
}




static void blink_cb(void *argument) {
		HAL_GPIO_TogglePin(GPIOD,blink_pin->pin.Pin );
}
