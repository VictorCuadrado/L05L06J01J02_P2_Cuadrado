#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "stm32f4xx_hal.h"
#include <stdlib.h> 
#include "main.h"

//Id de los hilos
//hilo principal del modulo pwm
osThreadId_t tid_pwm;
//hilo de testeo
osThreadId_t tid_pwm_test;

//funciones
//hilo principal del modulo pwm
int Init_pwm (void);  
void pwm (void *argument);
//hilo de testeo del modulo
int Init_pwm_test (void);  
void pwm_test (void *argument);
//Funciones preoperativas del pwm
void init_PE9 (void);
void initTimer(void);
static TIM_HandleTypeDef tim1;
void MX_TIM1_Init(void);

//conf del pin 
static GPIO_InitTypeDef PE9 ;


//cola de mensajes
//variable
osMessageQueueId_t pwm_MsgQueue;
//structura mensajes
typedef struct{
 uint16_t tono;   //en Hz
 uint16_t duracion;  // en periodos
} MSGQUEUE_pwm;


//Thread principal del modulo
int Init_pwm (void) {
	init_PE9(); //inicializar pin PE9
  MX_TIM1_Init(); //iniciar el pwm
	
	pwm_MsgQueue = osMessageQueueNew(10, sizeof(MSGQUEUE_pwm), NULL);

	if(pwm_MsgQueue ==NULL){
		return(-1);
	}
	
  tid_pwm = osThreadNew(pwm, NULL, NULL);
  if (tid_pwm == NULL) {
    return(-1);
  }

  return(0);
}

void pwm (void *argument) {
  (void)argument; //eliminar el warning por argumento vacio

	MSGQUEUE_pwm mensaje;
  while (1) {
		osMessageQueueGet(pwm_MsgQueue, &mensaje, NULL, osWaitForever);
		__HAL_TIM_SET_COMPARE(&tim1,TIM_CHANNEL_1,mensaje.tono);
		HAL_TIM_PWM_Start(&tim1, TIM_CHANNEL_1);
		osDelay(mensaje.duracion);
		HAL_TIM_PWM_Stop(&tim1, TIM_CHANNEL_1);
		
  }
}

//Thread de testeo
int Init_pwm_test (void) {
	
	
	
  tid_pwm_test = osThreadNew(pwm_test, NULL, NULL);
  if (tid_pwm_test == NULL) {
    return(-1);
  }

  return(0);
}

void pwm_test (void *argument) {
  (void)argument; //eliminar el warning por argumento vacio
	
	 MSGQUEUE_pwm msg1={.duracion=500, .tono=5000};
		osMessageQueuePut(pwm_MsgQueue,
                      &msg1,
                      0,
                      osWaitForever);
	
		MSGQUEUE_pwm msg2={.duracion=500, .tono=1000};
		osMessageQueuePut(pwm_MsgQueue,
                      &msg2,
                      0,
                      osWaitForever);
		MSGQUEUE_pwm msg3={.duracion=500, .tono=5000};
		osMessageQueuePut(pwm_MsgQueue,
                      &msg3,
                      0,
                      osWaitForever);

  while (1) {
		
  }
}

void init_PE9 (void){

    /*Habilitacion de reloj GPIO B*/
    __HAL_RCC_GPIOE_CLK_ENABLE() ;

    PE9.Pin = GPIO_PIN_9 ;
    PE9.Mode = GPIO_MODE_AF_PP ;
    PE9.Pull = GPIO_NOPULL;
    PE9.Speed     = GPIO_SPEED_FREQ_LOW;
    PE9.Alternate =GPIO_AF1_TIM1;

    /*Init GPIOB Pins*/
    HAL_GPIO_Init( GPIOE, &PE9 ) ;
}



void MX_TIM1_Init(void) {
 TIM_OC_InitTypeDef sConfigOC={0};
 __HAL_RCC_TIM1_CLK_ENABLE();

 tim1.Instance = TIM1;
 tim1.Init.Prescaler = 1;
 tim1.Init.CounterMode = TIM_COUNTERMODE_UP;
 tim1.Init.Period = 21000;
 tim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
 HAL_TIM_PWM_Init(&tim1);

 sConfigOC.OCMode = TIM_OCMODE_PWM1;
 sConfigOC.Pulse = 4200    ;
 sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
 sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
 HAL_TIM_PWM_ConfigChannel(&tim1, &sConfigOC, TIM_CHANNEL_1);
}