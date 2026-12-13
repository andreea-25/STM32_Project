/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdlib.h"
#include "stdio.h"
#include "string.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TASTA_OK 11
#define TASTA_ANULARE 12
#define TASTA_CONT_A 13
#define TASTA_CONT_B 14
#define TASTA_CONT_C 15
#define TASTA_STERGE 16
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Bancomat1 */
osThreadId_t Bancomat1Handle;
const osThreadAttr_t Bancomat1_attributes = {
  .name = "Bancomat1",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Bancomat2 */
osThreadId_t Bancomat2Handle;
const osThreadAttr_t Bancomat2_attributes = {
  .name = "Bancomat2",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Audit */
osThreadId_t AuditHandle;
const osThreadAttr_t Audit_attributes = {
  .name = "Audit",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for Operator */
osThreadId_t OperatorHandle;
const osThreadAttr_t Operator_attributes = {
  .name = "Operator",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for Queue */
osMessageQueueId_t QueueHandle;
const osMessageQueueAttr_t Queue_attributes = {
  .name = "Queue"
};
/* Definitions for mutexContA */
osMutexId_t mutexContAHandle;
const osMutexAttr_t mutexContA_attributes = {
  .name = "mutexContA"
};
/* Definitions for mutexContB */
osMutexId_t mutexContBHandle;
const osMutexAttr_t mutexContB_attributes = {
  .name = "mutexContB"
};
/* Definitions for mutexContC */
osMutexId_t mutexContCHandle;
const osMutexAttr_t mutexContC_attributes = {
  .name = "mutexContC"
};
/* Definitions for mutexUart */
osMutexId_t mutexUartHandle;
const osMutexAttr_t mutexUart_attributes = {
  .name = "mutexUart"
};
/* Definitions for mutexLcd */
osMutexId_t mutexLcdHandle;
const osMutexAttr_t mutexLcd_attributes = {
  .name = "mutexLcd"
};
/* USER CODE BEGIN PV */
int32_t sold[3]={1000, 1000, 1000};
uint8_t stresMode=0;
const int pin[3]={1111,2222,3333};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void *argument);
void StartBancomat1(void *argument);
void StartBancomat2(void *argument);
void StartAudit(void *argument);
void StartOperator(void *argument);

/* USER CODE BEGIN PFP */
void Log_Write(char *msg);
osMutexId_t MutexCont(int cont);
void LedCont(int cont, GPIO_PinState stare);
void Bancomat(int id);
int Random(int min, int max, unsigned int *copy);
void LCD_ScrieRand(int rand,char *text);
int Citire_Tastatura(int nr);
int TastaCifra(int tasta);
int AsteaptaTasta(int id);
int AlegeCont(int id);
int CitesteNumar(int id, char *text);
void AfiseazaMesaj(int id, char *text);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
volatile int ultimOk = 0;
volatile int ultimSoldSursa = 0;
volatile int ultimSoldDestinatie = 0;
//solduri sursa/destinatie si status tranzactie global var

void Log_Write(char *msg)
{
	if(osMutexAcquire(mutexUartHandle, osWaitForever)==osOK)
	{
		HAL_UART_Transmit(&huart2, msg, strlen(msg),HAL_MAX_DELAY);
		osMutexRelease(mutexUartHandle);
	}
}
osMutexId_t MutexCont(int cont)
{
	switch(cont)
	{
		case 0: return mutexContAHandle;
		case 1: return mutexContBHandle;
		case 2: return mutexContCHandle;
		default: return 0;
	}
}

void LedCont(int cont, GPIO_PinState stare)
{
	switch(cont)
	{
		case 0: HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, stare); break;
		case 1: HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, stare); break;
		case 2: HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, stare); break;
	}
}

int Random(int min, int max, unsigned int *copy)
{
	return min+ rand_r(copy) % (max-min+1);
}

void Bancomat(int id)
{
	unsigned int copy=id;
	char mesaj[100];



	for(;;)
	{
		int cont=AlegeCont(id);
		int pinIntrodus=CitesteNumar(id,"PIN");
		if(pinIntrodus==-1)
		{
			AfiseazaMesaj(id,"ANULAT");
			continue;
		}
		if(pinIntrodus!=pin[cont])
		{
			AfiseazaMesaj(id,"PIN GRESIT");
			continue;
		}

		int sumaMax;
		for(;;)
		{
			sumaMax=CitesteNumar(id, "MAX");
			if(sumaMax==-1)
				break;
			osMutexAcquire(MutexCont(cont), osWaitForever);
			int soldCurent=sold[cont];
			osMutexRelease(MutexCont(cont));

			if(sumaMax<10)
				AfiseazaMesaj(id,"MINIM 10");
			else if(sumaMax > soldCurent)
				AfiseazaMesaj(id,"PREA MULT");
			else
				break;
		}

		if(sumaMax == -1)
		{
			AfiseazaMesaj(id, "ANULAT");
			continue;
		}

		snprintf(mesaj, sizeof(mesaj), "B%d: CONT %c MAX %d\r\n", id,'A'+cont,sumaMax);
		Log_Write(mesaj);
		AfiseazaMesaj(id,"SESIUNE OK");

		int buget=sumaMax;
		int refuzat=0;

		while(buget>=10)
		{
			snprintf(mesaj, sizeof(mesaj),"B%d: %c REST %d", id, 'A'+cont,buget);

			int asteptare;
			if(stresMode)
				asteptare=Random(5,20,&copy);
			else
				asteptare=Random(500,2000,&copy);
			osDelay(asteptare);

			int sursa=cont;
			int destinatie=(sursa +Random(1,2,&copy))%3;
			int limita= (buget<350)? buget:350;
			int suma= Random(10,limita,&copy);

			int primul =(sursa<destinatie)? sursa :destinatie;
			int aldoilea= (sursa<destinatie )? destinatie: sursa;
			osMutexAcquire(MutexCont(primul), osWaitForever);
			osMutexAcquire(MutexCont(aldoilea), osWaitForever);

			LedCont(sursa,GPIO_PIN_SET);
			LedCont(destinatie, GPIO_PIN_SET);

			int ok=0;
			if(sold[sursa]>=suma)
			{
				osDelay(100);
				sold[sursa]-=suma;
				sold[destinatie]+=suma;
				ok=1;
			}

			LedCont(sursa,GPIO_PIN_RESET);
			LedCont(destinatie,GPIO_PIN_RESET);
			osMutexRelease(MutexCont(aldoilea));
			osMutexRelease(MutexCont(primul));

			snprintf(mesaj, sizeof(mesaj),"BANCOMAT%d: %c%c %d LEI %s\r\n",id, 'A'+sursa, 'A'+destinatie,suma,ok? "OK":"REFUZAT");
			LCD_ScrieRand(id-1,mesaj);
			Log_Write(mesaj);

			if(!ok)
			{
				refuzat=1;
				break;
			}
			buget-=suma;


		}
		if(refuzat)
			AfiseazaMesaj(id,"SOLD INSUF");
		else
			AfiseazaMesaj(id,"GATA");

	}
}

void LCD_ScrieRand(int rand, char* text)
{
	char linie[17];
	snprintf(linie, sizeof(linie),"%-16s",text);

	if(osMutexAcquire(mutexLcdHandle, osWaitForever)==osOK)
	{
		LCD_SetCursor(rand,0);
		LCD_Print(linie);
		osMutexRelease(mutexLcdHandle);
	}
}
int Citire_Tastatura(int nr)
{
	const int rand1[4]={GPIO_PIN_0, GPIO_PIN_1,GPIO_PIN_2, GPIO_PIN_3};
	const int col1[4]={GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6,GPIO_PIN_7};
	const rand2[4]={GPIO_PIN_12, GPIO_PIN_13,GPIO_PIN_14, GPIO_PIN_15};
	const col2[4]={GPIO_PIN_8,GPIO_PIN_9, GPIO_PIN_10,GPIO_PIN_11};

	GPIO_TypeDef *portRand;
	GPIO_TypeDef *portCol;
	const int *pinRand;
	const int *pinCol;

	if(nr==1)
	{
		portRand=GPIOC; pinRand=rand1;
		portCol=GPIOC; pinCol=col1;
	}
	else
	{
		portRand=GPIOB;pinRand=rand2;
		portCol=GPIOC;pinCol=col2;
	}

	for(int r=0;r<4;r++)
	{
		HAL_GPIO_WritePin(portRand, pinRand[r], GPIO_PIN_RESET);
		for (int i=0;i<100;i++);
		for(int c=0;c<4;c++)
		{
			if(HAL_GPIO_ReadPin(portCol, pinCol[c])==GPIO_PIN_RESET)
			{
				HAL_GPIO_WritePin(portRand, pinRand[r], GPIO_PIN_SET);
				return r*4 +c +1;
			}
		}
		HAL_GPIO_WritePin(portRand, pinRand[r], GPIO_PIN_SET);
	}
	return 0;
}

int TastaCifra(int tasta)
{
	if(tasta>=1 && tasta<=9)
		return tasta;
	else if(tasta==10)
		return 0;
	return -1;
}

int AsteaptaTasta(int id)
{
	int tasta=Citire_Tastatura(id);
	while(tasta==0)
	{
		osDelay(20);
		tasta=Citire_Tastatura(id);
	}
	while(Citire_Tastatura(id)!=0)
	{
		osDelay(20);
	}
	return tasta;
}

int AlegeCont(int id)
{
	char text[17];
	snprintf(text, sizeof(text),"B%d : ALEGE CONT",id);
	LCD_ScrieRand(id-1,text);
	for(;;)
	{
		int tasta=AsteaptaTasta(id);
		if(tasta>=TASTA_CONT_A && tasta<=TASTA_CONT_C)
			return tasta- TASTA_CONT_A;
		osDelay(20);
	}
}

int CitesteNumar(int id,  char *text)
{
    int valoare = 0;
    int nrCifre = 0;
    char linie[17];

    for (;;)
    {
        if (nrCifre == 0)
            snprintf(linie, sizeof(linie), "B%d: %s", id, text);             // camp gol
        else
            snprintf(linie, sizeof(linie), "B%d: %s %d", id, text, valoare);
        LCD_ScrieRand(id - 1, linie);

        int tasta = AsteaptaTasta(id);
        int cifra = TastaCifra(tasta);

        if (cifra >= 0 && nrCifre < 4)
        {
            valoare = valoare * 10 + cifra;
            nrCifre++;
        }
        else if (tasta == TASTA_STERGE && nrCifre > 0)
        {
            valoare = valoare / 10;
            nrCifre--;
        }
        else if (tasta == TASTA_OK && nrCifre > 0)
        {
            return valoare;
        }
        else if (tasta == TASTA_ANULARE)
        {
            return -1;
        }
    }
}

void AfiseazaMesaj(int id, char *text)
{
	char linie[17];
	snprintf(linie, sizeof(linie), "B%d: %s",id, text);
	LCD_ScrieRand(id-1, linie);
	osDelay(1000);
}
void Verifica_Buton_Stres(void)
{
	if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET)
	{
		osDelay(30);
		if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET)
		{
			stresMode = !stresMode;
			if (stresMode)
				Log_Write("STRES ON\r\n");
			else
				Log_Write("STRES OFF\r\n");

			while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET)
			{
				osDelay(10);
			}
		}
	}
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  LCD_Init(&hi2c1);
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Create the mutex(es) */
  /* creation of mutexContA */
  mutexContAHandle = osMutexNew(&mutexContA_attributes);

  /* creation of mutexContB */
  mutexContBHandle = osMutexNew(&mutexContB_attributes);

  /* creation of mutexContC */
  mutexContCHandle = osMutexNew(&mutexContC_attributes);

  /* creation of mutexUart */
  mutexUartHandle = osMutexNew(&mutexUart_attributes);

  /* creation of mutexLcd */
  mutexLcdHandle = osMutexNew(&mutexLcd_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of Queue */
  QueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &Queue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of Bancomat1 */
  Bancomat1Handle = osThreadNew(StartBancomat1, NULL, &Bancomat1_attributes);

  /* creation of Bancomat2 */
  Bancomat2Handle = osThreadNew(StartBancomat2, NULL, &Bancomat2_attributes);

  /* creation of Audit */
  AuditHandle = osThreadNew(StartAudit, NULL, &Audit_attributes);

  /* creation of Operator */
  OperatorHandle = osThreadNew(StartOperator, NULL, &Operator_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PC0 PC1 PC2 PC3 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin PA8 PA9 PA10 */
  GPIO_InitStruct.Pin = LD2_Pin|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PC4 PC5 PC6 PC7
                           PC8 PC10 PC11 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8|GPIO_PIN_10|GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PB12 PB13 PB14 PB15 */
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PC9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
    char test[17];
    for (;;)
    {

osDelay(1000);
    }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartBancomat1 */
/**
* @brief Function implementing the Bancomat1 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartBancomat1 */
void StartBancomat1(void *argument)
{
  /* USER CODE BEGIN StartBancomat1 */
  /* Infinite loop */
  for(;;)
  {

	  Bancomat(1);
    osDelay(1);
  }
  /* USER CODE END StartBancomat1 */
}

/* USER CODE BEGIN Header_StartBancomat2 */
/**
* @brief Function implementing the Bancomat2 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartBancomat2 */
void StartBancomat2(void *argument)
{
  /* USER CODE BEGIN StartBancomat2 */
  /* Infinite loop */
  for(;;)
  {
	Bancomat(2);
    osDelay(1);
  }
  /* USER CODE END StartBancomat2 */
}

/* USER CODE BEGIN Header_StartAudit */
/**
* @brief Function implementing the Audit thread.
* @param argument: Not used
* @retval None
*/
#define TOTAL_INITIAL 3000
/* USER CODE END Header_StartAudit */
void StartAudit(void *argument)
{
  /* USER CODE BEGIN StartAudit */
  /* Infinite loop */
for(;;)
	  { //Buton audit handler cu debounce
	    if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET)
	    {
	    	osDelay(50);
	      if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET)
	      {
	    	  osDelay(950); // asteapta 950ms+50 de debounce
	    	  int t0 = osKernelGetTickCount();

	    	  osMutexAcquire(MutexCont(0), 1000);
	    	  osMutexAcquire(MutexCont(1), 1000);
	    	  osMutexAcquire(MutexCont(2), 1000);

	    	  int delay = osKernelGetTickCount() - t0;
	    	  int total=sold[0]+sold[1]+sold[2];

	    	  osMutexRelease(MutexCont(0));
	    	  osMutexRelease(MutexCont(1));
	    	  osMutexRelease(MutexCont(2));

	    	  char msg[100];
	    	  if (total == TOTAL_INITIAL)
	    	  	  {
	    	      	  snprintf(msg, sizeof(msg), "AUDIT OK %d INTARZIERE %luMS\r\n",total, (unsigned long)delay);
	    	      }
	    	  else
	    	  	  {
	    		  	  snprintf(msg, sizeof(msg), "AUDIT FAIL %d INTARZIERE %luMS\r\n",total, (unsigned long)delay);
	    		  	  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
	    	  	  }

	    	  HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

	        while (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET)
	          osDelay(10);
	      }
	    }
	    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
	    osDelay(10);
	  }
  /* USER CODE END StartAudit */
}

/* USER CODE BEGIN Header_StartOperator */
/**
* @brief Function implementing the Operator thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartOperator */
void StartOperator(void *argument)
{
  /* USER CODE BEGIN StartOperator */
  	uint8_t comanda;
	  char msg[100];
  /* Infinite loop */
  for(;;)
  {
 Verifica_Buton_Stres();

	  	  if (HAL_UART_Receive(&huart2, &comanda, 1, 10) == HAL_OK)
	  	  {
	  		  if (comanda == 'r')
	  		  {
	  			  uint32_t startTick = osKernelGetTickCount();
	  			  while ((osKernelGetTickCount() - startTick) < 1000)
	  			  {
	  				  /* lucreaza in continuu pe CPU timp de 1000ms, fara sa faca osDelay */
	  			  }

	  			    osMutexAcquire(mutexContAHandle, osWaitForever);
	  				osMutexAcquire(mutexContBHandle, osWaitForever);
	  				osMutexAcquire(mutexContCHandle, osWaitForever);

	  				int32_t a = sold[0];
	  				int32_t b = sold[1];
	  				int32_t c = sold[2];

	  				osMutexRelease(mutexContCHandle);
	  				osMutexRelease(mutexContBHandle);
	  				osMutexRelease(mutexContAHandle);

	  			  snprintf(msg, sizeof(msg), "RAPORT: A=%ld B=%ld C=%ld\r\n", (long)a, (long)b, (long)c);
	  			  Log_Write(msg);
	  		  }
	  		  else
	  		  {
	  			  Log_Write("COMANDA NECUNOSCUTA\r\n");
	  		  }
	  	  }

	  	  osDelay(50);  }
  /* USER CODE END StartOperator */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
