#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "stm32f4xx_hal.h"
#include <stdlib.h> 

#define T_REBOTE_MS  50
#define T_LARGA   1000

//threads id 
osThreadId_t tid_joy;
osThreadId_t tid_joy_test;

// Funciones 
char leer_gesto(void);
//Hilo principal
int Init_joy (void);  
void joy (void *argument);
//Hilo de testeo
int Init_joy_test (void);  
void joy_test (void *argument);
//timers
void Timer_rebote_Callback(void *arg);
void Timer_larga_Callback(void *arg);

osTimerId_t tim_joy_rebote;
osTimerId_t tim_joy_larga;


//GESTOS

typedef struct{
	uint8_t LARGA;
	char    Gesto; // U (UP//arriba) D(DOWN abajo) L(LEFT izquierda) R(RIGHT derecha) C(CENTER centro)
} MSGQUEUE_joystick_t;


//variable detectorade pulso largo
uint8_t accion_activa=0;

// cola
MSGQUEUE_joystick_t mensaje;
osMessageQueueId_t joy_MsgQueue;
		
typedef struct  {
	  GPIO_InitTypeDef pin;
		GPIO_TypeDef *port;
		int delay;
		uint8_t counter;
} mygpio_pin;

mygpio_pin pinB0;
mygpio_pin pinB7;
mygpio_pin pinB14;

GPIO_InitTypeDef GPIO_InitStruct;


int Init_joy (void) {	
	/*Configuracion joystick */
	/*Habilitacion reloj B*/
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
		/*Habilitacion reloj E*/
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_6;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	//Configuracion pines B
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	// Puerto B PIN 10 ARRIBA -> 15
	GPIO_InitStruct.Pin = GPIO_PIN_10;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	// Puerto B PIN 11 DERECHA -> 16
	GPIO_InitStruct.Pin = GPIO_PIN_11;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	//Configuracion pines E
	// Puerto B PIN 12 ABAJO -> 12
	GPIO_InitStruct.Pin = GPIO_PIN_12;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	// Puerto B PIN 14 IZQUIERDA -> 13
	GPIO_InitStruct.Pin = GPIO_PIN_14;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

	// Puerto B PIN 15 CENTRO -> 14
	GPIO_InitStruct.Pin = GPIO_PIN_15;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	//Iniciar timers
  tim_joy_rebote=osTimerNew(Timer_rebote_Callback,osTimerOnce,NULL,NULL);
	tim_joy_larga=osTimerNew(Timer_larga_Callback,osTimerOnce,NULL,NULL);
	
	joy_MsgQueue = osMessageQueueNew(10,sizeof(MSGQUEUE_joystick_t),NULL);    
	if(joy_MsgQueue ==NULL){
       return(-1);
   }
	
  tid_joy = osThreadNew(joy,NULL, NULL);
  if (tid_joy == NULL) {
    return(-1);
  }
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
	
  return(0);
}
 
void joy (void *argument) {
  (void)argument;
	
	while (1){	
    osThreadFlagsWait(0x01U, osFlagsWaitAny, osWaitForever);// esperar movimiento

    osTimerStart(tim_joy_rebote, T_REBOTE_MS);   /* reinicia el timer en cada rebote */
  }
}

int Init_joy_test (void){
	tid_joy_test=osThreadNew(joy_test,NULL,NULL);
	if(tid_joy_test==NULL){
		return(-1);
	}
	return(0);
}
void joy_test (void *argument){
	(void)argument;
	MSGQUEUE_joystick_t msg;
	while(1){
		osMessageQueueGet(joy_MsgQueue, &msg,NULL,osWaitForever);
		
	}
}


//Gestion del callback
void EXTI15_10_IRQHandler(void){
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_14);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}
//Gestion del callback sobrevoltaje
void EXTI9_5_IRQHandler(void){
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
	(void)GPIO_Pin;
	osThreadFlagsSet(tid_joy, 0x01U);
	
	
	
}

///Gestion de rebotes
void Timer_rebote_Callback(void *arg) {
	
	(void)arg;
  char g= leer_gesto();
	if(accion_activa==0){ //se ha enpezado una pulsacion
		if(g !=0){
			accion_activa=1;
			mensaje.Gesto=g;
			mensaje.LARGA=0;
			osTimerStart(tim_joy_larga,T_LARGA);
		}
	}else{ // Comprabar si se ha soltado una tecla
		if(g == 0){
			osTimerStop(tim_joy_larga);
			if (mensaje.LARGA == 0) {                     // la larga ya se envió antes
        osMessageQueuePut(joy_MsgQueue, &mensaje, 0, 0);
      }
			accion_activa=0;
		}
	}
	
	

}

void Timer_larga_Callback(void *arg){
	(void)arg;
  if (accion_activa && leer_gesto() == mensaje.Gesto) {
    mensaje.LARGA = 1;
    osMessageQueuePut(joy_MsgQueue, &mensaje, 0, 0);
  }
}


/* Lee qué dirección está pulsada (0 si ninguna) */
char leer_gesto(void) {
	if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_6) == GPIO_PIN_RESET){
		return 'O';
	}
  if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_10) == GPIO_PIN_SET){ 
		return 'U';
	}
  if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11) == GPIO_PIN_SET){
		return 'R';
	}
  if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_12) == GPIO_PIN_SET){
		return 'D';
	}
  if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_14) == GPIO_PIN_SET){ 
		return 'L';
	}
  if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_15) == GPIO_PIN_SET){
		return 'C';
	}
  return 0;
}