#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include <Driver_I2C.h>

#define INA_ADDR 0x40U
#define LM75B_ADDR 0x48U
#define LM75B_REG_TMP 0x00U

 
osThreadId_t tid_I2C;                        // thread id
osThreadId_t tid_test;                       // test thread id
 
void I2C_Thread (void *argument);            // thread function
void I2C_th_test(void *argument);            // test thread

#define INA_RSHUNT        0.002       // Ohmios
#define INA_CURRENT_LSB   0.0001 // 10 uA/bit (>= Imax/2^15; con Imax = 3.2 A -> 97.7 uA)
#define INA_POWER_LSB     (25.0 * INA_CURRENT_LSB)   // 2.5 mW/bit

// Configuracion: AVG=16 (010), VBUSCT=1.1ms (100), VSHCT=1.1ms (100), MODE=111 (shunt+bus continuo)
// 0x4000 | (2<<9) | (4<<6) | (4<<3) | 7 = 0x4527
#define INA_CONFIG_VALUE  0x4527U

// Calibracion: CAL = 0.00512 / (Current_LSB * Rshunt)
#define INA_CAL_VALUE     ((uint16_t)(0.00512 / (INA_CURRENT_LSB * INA_RSHUNT)))

//Message Queue use to communicate with principal

//pricipal a i2c
osMessageQueueId_t I2C_MsgQueue;
//i2c a principal
osMessageQueueId_t I2C__sal_MsgQueue;

//INA226 Operations
/*
Power = Current * BusVoltage/20000
Current = ShuntVoltage * CalibrationRegister/2048

Registers --> Page 22 of data sheet
*/

//LM75B Operations
/*
Temperatura codificada en Ca2
Tiene 16 bits = 2 bytes, Si MSB a 0, temperatura positiva
Cº = (Temp data)*0.125 --> positivo si 0, negativo si 1

Registros que no sinteresan --> Los 6 primeros bits a 0, los ultimos dos
                                sirven para seleccionar 1 entre 4 registros
*/

//Variables I2C
extern ARM_DRIVER_I2C Driver_I2C1;
static ARM_DRIVER_I2C* I2C_drv = &Driver_I2C1;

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



//Funciones I2C
void I2C_CallBack(uint32_t event);
void Init_I2C_Bus(void);
//double I2C_Read(uint8_t sensor, uint16_t num_bytes);
double I2C_Read_LM75B_Temp(void);
void I2C_Init_INA226(void);
double I2C_Read_INA226_V(void);
double I2C_Read_INA226_I(void);
void I2C_Write(uint8_t addr, uint8_t reg, uint16_t value);

//Mejoras del sistema
double I2C_Read_INA226_P(void);
void I2C_Exces_consume(uint8_t voltaje_limite);
uint16_t voltaje_lim=12;

int Init_Th_I2C (void) {
  
  //I2C Initialization
  Init_I2C_Bus();
  I2C__sal_MsgQueue = osMessageQueueNew(10, sizeof(double), NULL);
		if(I2C__sal_MsgQueue ==NULL){
		return(-1);
	}
  I2C_MsgQueue = osMessageQueueNew(10, sizeof(MSGQUEUE_I2C), NULL);
	if(I2C_MsgQueue ==NULL){
		return(-1);
	}
  
  const osThreadAttr_t attr_I2C = {.name = "Th_I2C"};
  
  tid_I2C = osThreadNew(I2C_Thread, NULL, &attr_I2C);
  if (tid_I2C == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void I2C_Thread (void *argument) {
	(void)argument;
	I2C_Init_INA226();
  //double temp, voltaje, intensidad;
  I2C_Read_LM75B_Temp();
	I2C_Read_LM75B_Temp();
  uint8_t buf[3];
  buf[0] = 0x00;
	double salida;
	MSGQUEUE_I2C mensaje;
	I2C_Exces_consume(12);
  while (1) {
    osMessageQueueGet(I2C_MsgQueue, &mensaje, NULL, osWaitForever);
		I2C_Exces_consume(voltaje_lim);
		if(mensaje.operacion == 0) {
					I2C_Write(mensaje.sensor, mensaje.registro, mensaje.dato);
				} else {
					if(mensaje.sensor == 0x48U && mensaje.medida == 'T') {
						salida = I2C_Read_LM75B_Temp();
					} else if(mensaje.sensor == 0x40U) {
						if (mensaje.medida == 'V') {
							salida = I2C_Read_INA226_V();
						} else if(mensaje.medida == 'A') {
							salida = I2C_Read_INA226_I();
						} else if(mensaje.medida == 'W'){
							salida = I2C_Read_INA226_P();
						}
					} else {
						salida = -1.0;
					}
					osMessageQueuePut(I2C__sal_MsgQueue, &salida, 0, osWaitForever);
				}
		
		
    }
}


//********************TEST THREAD CONFIGURATION***********************//
int Init_I2C_test (void){
	tid_test = osThreadNew(I2C_th_test, NULL, NULL);
	
	
	if(I2C__sal_MsgQueue ==NULL){
		return(-1);
	}
	
  if (tid_I2C == NULL) {
    return(-1);
  }
 
  return(0);
}

void I2C_th_test (void* argument){
    /*
		MSGQUEUE_I2C msg={.operacion=1 ,.sensor=0x40U,.medida='V'};
		osMessageQueuePut(I2C_MsgQueue,
                      &msg,
                      0,
                      osWaitForever);
    double salida;
		osMessageQueueGet(I2C__sal_MsgQueue, &salida, NULL, osWaitForever);
		
		MSGQUEUE_I2C msg1={.operacion=1 ,.sensor=0x40U,.medida='A'};
		osMessageQueuePut(I2C_MsgQueue,
                      &msg1,
                      0,
                      osWaitForever);
    
		osMessageQueueGet(I2C__sal_MsgQueue, &salida, NULL, osWaitForever);
		
		MSGQUEUE_I2C msg2={.operacion=1 ,.sensor=0x48U,.medida='T'};
		osMessageQueuePut(I2C_MsgQueue,
                      &msg2,
                      0,
                      osWaitForever);
    
		osMessageQueueGet(I2C__sal_MsgQueue, &salida, NULL, osWaitForever);
		
  
  while(1){
  
  }*/
}

//*********************************I2C CallBack*************************// 
//--> Call after finishing sending or receiving 
void I2C_CallBack(uint32_t event){  //event --> Event that is received
  
  if(event & ARM_I2C_EVENT_TRANSFER_DONE){
    osThreadFlagsSet(tid_I2C, 0x01U);  //EEverything OK
  } 
  
  if(event & (ARM_I2C_EVENT_TRANSFER_INCOMPLETE | ARM_I2C_EVENT_ADDRESS_NACK | ARM_I2C_EVENT_BUS_ERROR)){
    osThreadFlagsSet(tid_I2C, 0x02U); //Something went wrong
  }
  
}

//Funcion de inicialización del bus I2C
void Init_I2C_Bus(void){
    //I2C Initialization --> Initialice the necessary GPIO as well
  I2C_drv->Initialize(I2C_CallBack);
  
  //I2C Power Control --> Turn on the peripherial
  I2C_drv->PowerControl(ARM_POWER_FULL);
  
  //I2C Speed --> Standard 100KHz
  I2C_drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_STANDARD); //Standard is enough, we'll have less nosie
  
  //I2C Clean bus --> In case there was something left after a reset
  I2C_drv->Control(ARM_I2C_BUS_CLEAR, 0);
}

//LM75B
double I2C_Read_LM75B_Temp(void){
			uint8_t buf[3];
			buf[0] = 0x00; 	
			I2C_drv->MasterTransmit(LM75B_ADDR, buf, 1, true);      //buf --> Puntero a la primera direccion del array
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
			
			I2C_drv->MasterReceive(LM75B_ADDR, buf, 2, false);
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
		
			//Byte mas significativo se manda primero, por eso esta en [0]
			double temp=0;
			uint16_t aux;
			MSGQUEUE_I2C salida;
			uint8_t signo;

			salida.dato = (((uint16_t)buf[0] << 3) | buf[1]>>5)&0x07FF;    //Mover buf[1] 5 a la der. me deja solo con los 11 bits que quiero
			signo = (buf[0]>>7)&0x01U;
			if(signo == 1){ //Negativo
				aux = (~salida.dato+1);
				temp = (~salida.dato+1)*0.125;
				} else if (signo == 0){ //Positivo
						aux = salida.dato;
						temp = aux*0.125;
				}
			return temp;
	
}

//INA 226



void I2C_Init_INA226(void){
  uint8_t buf[3];

  // 1. Reset por software (bit 15). Deja todos los registros a valor por defecto
  buf[0] = 0x00U;                                  // Configuration Register
  buf[1] = 0x80U;                                  // 0x8000 -> MSB primero
  buf[2] = 0x00U;
  I2C_drv->MasterTransmit(INA_ADDR, buf, 3, false);
  osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
  osDelay(2);

  // 2. Configuracion: promedios, tiempos de conversion y modo
  buf[0] = 0x00U;                                  // Configuration Register
  buf[1] = (uint8_t)(INA_CONFIG_VALUE >> 8);
  buf[2] = (uint8_t)(INA_CONFIG_VALUE & 0xFFU);
  I2C_drv->MasterTransmit(INA_ADDR, buf, 3, false);
  osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
  

  // 3. Calibracion
  buf[0] = 0x05U;                                  // Calibration Register
  buf[1] = (uint8_t)(INA_CAL_VALUE >> 8);
  buf[2] = (uint8_t)(INA_CAL_VALUE & 0xFFU);
  I2C_drv->MasterTransmit(INA_ADDR, buf, 3, false);
	osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
}
double I2C_Read_INA226_V(void){
			uint8_t buf[2];
			buf[0]=0x02U; 
			double raw;
			I2C_drv->MasterTransmit(INA_ADDR, buf, 1, true);      //buf --> Puntero a la primera direccion del array
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
			
			I2C_drv->MasterReceive(INA_ADDR, buf, 2, false);
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
		
			raw = (((uint16_t)buf[0] << 8) | buf[1]) & 0x7FFFU;   // D15 siempre es 0
			return raw * 0.00125;

}

double I2C_Read_INA226_I(void){
			uint8_t buf[2];
			buf[0]=0x04U; 
			double raw;
			I2C_drv->MasterTransmit(INA_ADDR, buf, 1, true);      //buf --> Puntero a la primera direccion del array
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
			
			I2C_drv->MasterReceive(INA_ADDR, buf, 2, false);
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
		
			raw = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
			return raw * INA_CURRENT_LSB;

}

double I2C_Read_INA226_P(void){
			uint8_t buf[2];
			buf[0]=0x03U; 
			double raw;
			I2C_drv->MasterTransmit(INA_ADDR, buf, 1, true);      //buf --> Puntero a la primera direccion del array
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
			
			I2C_drv->MasterReceive(INA_ADDR, buf, 2, false);
			osThreadFlagsWait(0x001U|0x02U, NULL, osWaitForever);
		
			raw = ((uint16_t)buf[0] << 8) | buf[1]; 
			return raw * INA_POWER_LSB;

}

void I2C_Write(uint8_t addr, uint8_t reg, uint16_t value){
  uint8_t buf[3];

  buf[0] = reg;                      // Register pointer
  buf[1] = (uint8_t)(value >> 8);    // MSB primero
  buf[2] = (uint8_t)(value & 0xFFU); // LSB

  I2C_drv->MasterTransmit(addr, buf, 3, false);
  osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
}

void I2C_Exces_consume(uint8_t voltaje_limite){
	uint8_t buf[3];
	buf[0]=0x07U;
	uint16_t ALERT_LIMIT;
	ALERT_LIMIT= (uint16_t)((voltaje_limite / 0.00125) + 0.5);

  buf[1] = (uint8_t)(ALERT_LIMIT >> 8);// Enviar primero el byte mas significativo
  buf[2] = (uint8_t)(ALERT_LIMIT & 0xFF);// Enviar despues el byte menos significativo
	
  I2C_drv->MasterTransmit(INA_ADDR, buf, 3, true);
  osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever); //configurar el voltaje de alerta
	
	buf[0]=0x06U;
	buf[1]=0x20U;
	buf[2]=0x00U;
  I2C_drv->MasterTransmit(INA_ADDR, buf, 3, false);
  osThreadFlagsWait(0x01U | 0x02U, osFlagsWaitAny, osWaitForever);
	
}