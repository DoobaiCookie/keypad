/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbd_hid.h"
#include "i2c.h"
#include "ssd1306.h"
#include "fonts.h"
#include "w25q64jv.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
GPIO_TypeDef* Col_Ports[3] = {GPIOA, GPIOA, GPIOA};
uint16_t Col_Pins[3] = {COL0_Pin, COL1_Pin, COL2_Pin};
GPIO_TypeDef* Row_Ports[3] = {GPIOB, GPIOB, GPIOB};
uint16_t Row_Pins[3] = {ROW0_Pin, ROW1_Pin, ROW2_Pin};
uint8_t key_state[3][3] = {0};
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for USBHIDTask01 */
osThreadId_t USBHIDTask01Handle;
const osThreadAttr_t USBHIDTask01_attributes = {
  .name = "USBHIDTask01",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for KEYTask01 */
osThreadId_t KEYTask01Handle;
const osThreadAttr_t KEYTask01_attributes = {
  .name = "KEYTask01",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for OLEDTask01 */
osThreadId_t OLEDTask01Handle;
const osThreadAttr_t OLEDTask01_attributes = {
  .name = "OLEDTask01",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for KeyQueue01 */
osMessageQueueId_t KeyQueue01Handle;
const osMessageQueueAttr_t KeyQueue01_attributes = {
  .name = "KeyQueue01"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartUSBHIDTask02(void *argument);
void StartKEYTask01(void *argument);
void StartOLEDTask01(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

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
  /* creation of KeyQueue01 */
  KeyQueue01Handle = osMessageQueueNew (10, sizeof(uint8_t), &KeyQueue01_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of USBHIDTask01 */
  USBHIDTask01Handle = osThreadNew(StartUSBHIDTask02, NULL, &USBHIDTask01_attributes);

  /* creation of KEYTask01 */
  KEYTask01Handle = osThreadNew(StartKEYTask01, NULL, &KEYTask01_attributes);

  /* creation of OLEDTask01 */
  OLEDTask01Handle = osThreadNew(StartOLEDTask01, NULL, &OLEDTask01_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for USB_DEVICE */
  /* MX_USB_DEVICE_Init() in main.c (Cube가 여기 다시 넣으면 중복 초기화되므로 한 곳만 유지) */
  /* USER CODE BEGIN StartDefaultTask */
  (void)W25Q64JV_Init(); /* JEDEC는 Init 내부에서 검증. w25qxx osDelay → 스케줄러 이후만. SPI1/PA4 CS */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartUSBHIDTask02 */
/**
* @brief Function implementing the USBHIDTask01 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartUSBHIDTask02 */
void StartUSBHIDTask02(void *argument)
{
  /* USER CODE BEGIN StartUSBHIDTask02 */
    extern USBD_HandleTypeDef hUsbDeviceFS;
    uint8_t received_msg;

    // 1번 인격: 일반 키보드 데이터 형식 (9바이트: [0]=Report ID(1), [1]=수식키, [2]=예약, [3~8]=키1~6)
    uint8_t keyboard_report[9] = {0x01, 0, 0, 0, 0, 0, 0, 0, 0};

    // 2번 인격: 미디어 컨트롤러 데이터 형식 (2바이트: [0]=Report ID(2), [1]=버튼 비트맵)
    uint8_t media_report[2] = {0x02, 0x00};

    for(;;)
    {
      // 1. 우체통에서 쪽지가 올 때까지 대기 (무한정 대기)
      if (osMessageQueueGet(KeyQueue01Handle, &received_msg, NULL, osWaitForever) == osOK) {

        // 2. 받은 쪽지가 볼륨 조절 명령인지 팩트 체크
        if (received_msg == 0xE9 || received_msg == 0xEA) {

            // --- [미디어 컨트롤러 전송 모드] ---
            if (received_msg == 0xE9) {
                media_report[1] = 0x20; // Volume Up 비트 (디스크립터 기준 6번째 비트)
            } else if (received_msg == 0xEA) {
                media_report[1] = 0x40; // Volume Down 비트 (디스크립터 기준 7번째 비트)
            }

            // PC로 볼륨 명령 쏜다! (크기가 2바이트임에 주의)
            USBD_HID_SendReport(&hUsbDeviceFS, media_report, 2);

            // 다 돌렸으면 뗐다는 신호(0x00) 전송
            osDelay(20);
            media_report[1] = 0x00;
            USBD_HID_SendReport(&hUsbDeviceFS, media_report, 2);

        } else {

            // --- [일반 키보드 전송 모드] ---
            // received_msg가 0~8일 때 'a'(0x04)부터 시작
            keyboard_report[3] = 0x04 + received_msg;

            // PC로 일반 키 쏜다! (크기가 9바이트임에 주의)
            USBD_HID_SendReport(&hUsbDeviceFS, keyboard_report, 9);

            // 손가락 뗐다는 신호(0x00) 전송
            osDelay(20);
            keyboard_report[3] = 0x00;
            USBD_HID_SendReport(&hUsbDeviceFS, keyboard_report, 9);
        }
      }
    }
  /* USER CODE END StartUSBHIDTask02 */
}

/* USER CODE BEGIN Header_StartKEYTask01 */
/**
* @brief Function implementing the KEYTask01 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartKEYTask01 */
void StartKEYTask01(void *argument)
{
  /* USER CODE BEGIN StartKEYTask01 */
  /* Infinite loop */
  for(;;)
  {
      // 열(Column) 3개를 순서대로 훑는다
    for(int c = 0; c < 3; c++) {

      // 1. 현재 열(Col)에 전기를 쫙 뺀다 (0V 함정 파기)
      HAL_GPIO_WritePin(Col_Ports[c], Col_Pins[c], GPIO_PIN_RESET);

      // 2. 해당 열에 연결된 행(Row) 3개를 검사한다
      for(int r = 0; r < 3; r++) {

        // 만약 스위치가 눌려서 전기가 0V로 떨어졌다면?
        if(HAL_GPIO_ReadPin(Row_Ports[r], Row_Pins[r]) == GPIO_PIN_RESET) {

          // 3. [소프트웨어 디바운싱 & 상태 추적]
          // 방금 막 눌린 상태(key_state == 0)일 때만 반응한다.
          if(key_state[r][c] == 0) {

            osDelay(10); // 10ms 딜레이 (스위치 쇳조각 튀는 노이즈 무시 시간)
                         // 🚨 중요: HAL_Delay 쓰지 마라! osDelay를 써야 대기하는 동안 다른 태스크(OLED 등)가 일할 수 있다.

            // 10ms 뒤에도 여전히 눌려있으면 찐텐으로 누른 거다.
            if(HAL_GPIO_ReadPin(Row_Ports[r], Row_Pins[r]) == GPIO_PIN_RESET) {

              key_state[r][c] = 1; // "나 지금 꾹 누르고 있다"라고 상태 업데이트

              // 4. 눌린 스위치 번호 계산 (0~8)
              // (행 번호 * 3) + 열 번호. (예: 1행 2열이면 1*3 + 2 = 5번 키)
              uint8_t key_num = (r * 3) + c;

              // 5. ⭐️ 우체통에 쪽지 쑤셔 넣기 ⭐️
              // KeyQueue01Handle에 key_num 쪽지를 넣는다. (만약 큐가 꽉 찼으면 최대 10ms 기다림)
              osMessageQueuePut(KeyQueue01Handle, &key_num, 0, 10);
            }
          }
        }
        else {
          // 손을 뗐으면 (전압이 다시 3.3V로 올라왔으면) 상태를 0으로 초기화한다.
          // 그래야 다음에 다시 누를 때 쪽지를 또 보낼 수 있다.
          key_state[r][c] = 0;
        }
      }
      // 6. 다음 열(Col) 검사를 위해 함정을 다시 복구한다 (3.3V 채워넣기)
      HAL_GPIO_WritePin(Col_Ports[c], Col_Pins[c], GPIO_PIN_SET);
    }
    // 7. 스캔 주기 조절 (매트릭스 한 바퀴 다 돌고 10ms 쉬고 다시 스캔)
    osDelay(10);
  }
}
  /* USER CODE END StartKEYTask01 */


/* USER CODE BEGIN Header_StartOLEDTask01 */
/**
* @brief Function implementing the OLEDTask01 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartOLEDTask01 */
void StartOLEDTask01(void *argument)
{
  /* USER CODE BEGIN StartOLEDTask01 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartOLEDTask01 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    // 스위치 튀는 노이즈(바운싱) 막기 위한 시간 기록
    static uint32_t last_irq_time = 0;
    uint32_t current_time = HAL_GetTick();

    // PB12 핀에서 인터럽트가 터졌고, 마지막 인터럽트 이후 5ms가 지났다면 (노이즈 필터링)
    if (GPIO_Pin == GPIO_PIN_12 && (current_time - last_irq_time > 5))
    {
        uint8_t media_cmd = 0;

        // B상(PB13)의 핀 상태를 읽어서 돌린 방향을 팩트 체크한다.
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13) == GPIO_PIN_RESET) {
            media_cmd = 0xE9; // Volume Up (오른쪽으로 돌림)
        } else {
            media_cmd = 0xEA; // Volume Down (왼쪽으로 돌림)
        }

        // ⭐️ 중요: 인터럽트 안에서는 osWaitForever 쓰면 시스템 뻗음. 무조건 타임아웃 0으로 던져야 함.
        osMessageQueuePut(KeyQueue01Handle, &media_cmd, 0, 0);

        last_irq_time = current_time; // 시간 갱신
    }
}
/* USER CODE END Application */

