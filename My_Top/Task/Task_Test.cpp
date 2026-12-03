
#include "FreeRTOS.h"
#include "task.h"
#include "MC_Serial.hpp"
#include "My_Vofa.hpp"
#include "uorb.hpp"
#include "bsp.hpp"
#include "FocMotor_ClosedLoop.hpp"
#include "My_FM24V02A.hpp"
#include "SinDac.hpp"


extern TaskHandle_t SystemInitHandle;
extern TaskHandle_t TestHandle;
extern TaskHandle_t Task_VofaRxHandle;
extern TaskHandle_t DroneCANHandle;
extern TaskHandle_t MotorPubHandle;
extern TaskHandle_t CLIHandle;
extern TaskHandle_t VofaTxHandle;

void look_mem(void)
{
    printf("历史最低栈剩余 Sys:%d VofaRx:%d CLI:%d Can:%d Pub:%d VofaTx:%d 自己:%d 堆剩余:%d / %d\r\n",
           uxTaskGetStackHighWaterMark(SystemInitHandle),
           uxTaskGetStackHighWaterMark(Task_VofaRxHandle),
           uxTaskGetStackHighWaterMark(CLIHandle),
           uxTaskGetStackHighWaterMark(DroneCANHandle),
           uxTaskGetStackHighWaterMark(MotorPubHandle),
           uxTaskGetStackHighWaterMark(VofaTxHandle),
           uxTaskGetStackHighWaterMark(NULL), // 自己的任务栈
           xPortGetFreeHeapSize(), configTOTAL_HEAP_SIZE);
}

uint8_t add[]= {0x35,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0d,0x10,0x11,0x12,0x16,0x72};
uint8_t data_tx[]= {0x00,0x00,0x80,0xff,0x03,0x00,0x07,0x00,0x00,0xa5,0xa5,0x88,0x00,0xaC,0x02,0x08,0x00};

uint8_t len = sizeof(data_tx)/sizeof(data_tx[0]);
uint8_t data_rx1[20], data_rx2[20], data_rx3[20], data_rx4[20],data_rx5[20];

float DR1 = 0.1;//0.92极限
float DR2 = 0.2;//0.47
float DR3 = 0.3;//0.45
float ARR = 5250;
void test_laji1()
{
    vTaskDelay(pdMS_TO_TICKS(100));
    
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint16_t)(ARR*DR1));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint16_t)(ARR*DR2));
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint16_t)(ARR*DR3));        

    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);
    __HAL_TIM_ENABLE(&htim1); // 使能定时器外设


    vTaskDelay(pdMS_TO_TICKS(100));
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_SET);

    vTaskDelay(pdMS_TO_TICKS(100));
    M1.Current_Auto_Calibration(true);
    vTaskDelay(pdMS_TO_TICKS(100));
    M1.Current_Auto_Calibration(false);

}

#include "rs422.hpp"


void test_laji2()
{
    rs422_1.rs422_send_data(data_tx, len);
    rs422_2.rs422_send_data(add, len);
    vTaskDelay(pdMS_TO_TICKS(100));
    rs422_1.rs422_read_data(data_rx2, len);
    rs422_2.rs422_read_data(data_rx3, len);
    vTaskDelay(pdMS_TO_TICKS(100));
}




HAL_StatusTypeDef ret1, ret2;

void Task_Test(void *argument)
{
    printf("1-任务启动中\r\n");
    ret1 = FM24V02A0.write(0x00, add, len); //写入多个寄存器
    vTaskDelay(pdMS_TO_TICKS(100));
    ret2 = FM24V02A0.read(0x00, data_rx1, len); //读取多个寄存器
    

    // test_laji1();
    while (1)
    {
        
        // HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, V1*4095/3.3f); // 设置DAC通道1的值
        // HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, V2*4095/3.3f); // 设置DAC通道2的值
        // HAL_DAC_Start(DAC1_hdac, DAC_CHANNEL_1);
        // HAL_DAC_Start(DAC1_hdac, DAC_CHANNEL_2);
        
        M1.laji++;
        test_laji2();
        printf("2:laji:%d %d\r\n", M1.laji);
        vTaskDelay(pdMS_TO_TICKS(1000));

    }
}



