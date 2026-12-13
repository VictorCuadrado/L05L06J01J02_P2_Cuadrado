#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "stm32f4xx_hal.h"
#include <stdlib.h> 
#include "Driver_USART.h"
#include <string.h>
#include <stdio.h>
#include "com.h"
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

osThreadId_t tid_com;                        // thread id
osThreadId_t tid_com_test;                   // thread test

//Driver Uart
extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *USARTdrv = &Driver_USART3;

#define FLAG_SEND_DONE  0x01U
#define FLAG_RX_DONE    0x02U

//thread principal
int Init_com (void);  
void com (void *argument);
//thread de testeo
int Init_com_test (void);  
void com_test (void *argument);                   // thread function
//funciones para inicair el Usart
void USART_callback (uint32_t event);
int USART_Init (void);

//cola de mensajes
osMessageQueueId_t com_MsgQueue;


//Hilo de Com
int Init_com (void) {
	
    //Iniciar la cola de mensajes
    com_MsgQueue = osMessageQueueNew(10, sizeof(MSGQUEUE_com_t), NULL);
    if(com_MsgQueue ==NULL){
        return(-1);
    }
		
    //Iniciar el USART
    if(USART_Init() != 0){
        return -1;
    }

    //Iniciar el hilo
		const osThreadAttr_t attr = { .stack_size = 1024 };
    tid_com = osThreadNew(com, NULL, &attr);
		if (tid_com == NULL) {
			return(-1);
		}

  return(0);
}

void com (void *argument) {
    (void)argument; //eliminar el warning por argumento vacio

    MSGQUEUE_com_t mensaje;

  while (1) {
while (1) {
    osMessageQueueGet(com_MsgQueue, &mensaje, NULL, osWaitForever);
    USARTdrv->Send(mensaje.mensaje, strlen(mensaje.mensaje));
    osThreadFlagsWait(FLAG_SEND_DONE, osFlagsWaitAny, 100);
}
		
				

  }
}

//Hilo de testeo
int Init_com_test (void) {
  tid_com_test = osThreadNew(com_test, NULL, NULL);
  if (tid_com_test == NULL) {
    return(-1);
  }

  return(0);
}

void com_test (void *argument) {
    (void)argument; //eliminar el warning por argumento vacio
	MSGQUEUE_com_t mensaje={.mensaje="hola\n\r"}; /// inportante poner el \r
  while (1) {
    //USARTdrv->Send("hola\r\n", 6);
		osMessageQueuePut(com_MsgQueue, &mensaje, 0, 0);
		osDelay(1000);
  }
}

//Funciones del inicializacion de UART
void USART_callback (uint32_t event) {
  if (event & ARM_USART_EVENT_SEND_COMPLETE){
        osThreadFlagsSet(tid_com, FLAG_SEND_DONE);
    }
  if (event & ARM_USART_EVENT_RECEIVE_COMPLETE){
        osThreadFlagsSet(tid_com, FLAG_RX_DONE);
    }
}

int USART_Init (void) {
  if (USARTdrv->Initialize(USART_callback) != ARM_DRIVER_OK){
        return -1;
    }
  if (USARTdrv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK){
        return -1;
    }

  if (USARTdrv->Control(ARM_USART_MODE_ASYNCHRONOUS |
                        ARM_USART_DATA_BITS_8       |
                        ARM_USART_PARITY_NONE       |
                        ARM_USART_STOP_BITS_1       |
                        ARM_USART_FLOW_CONTROL_NONE,
                        115200) != ARM_DRIVER_OK){
            return -1;
    }

  USARTdrv->Control(ARM_USART_CONTROL_TX, 1);   // habilitar transmisor
  USARTdrv->Control(ARM_USART_CONTROL_RX, 1);   // habilitar receptor
  return 0;
}