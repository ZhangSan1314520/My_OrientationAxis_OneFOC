#include "rs422.hpp"
#include <cstring>
RS422* RS422::rs422_list[4] = {nullptr}; // rs422 对象地址列表
uint8_t RS422::rs422_num = 0;

RS422 rs422_1(RS422_1_huart);
RS422 rs422_2(RS422_2_huart);


void RS422::rs422_init()
{

    if(rs422_huart->hdmarx == nullptr) 
    {
        //UART 没有DMA句柄
        Error_Handler();
    }
    rs422_huart->RxEventCallback =My_Encode_Callback; // 绑定接收回调函数
    rs422_huart->ErrorCallback = My_Encode_ErrorCallback; // 绑定错误回调函数
    if(HAL_UARTEx_ReceiveToIdle_DMA(rs422_huart,rs422.rx_buf,sizeof(rs422.rx_buf)) != HAL_OK)//开启接收中断
    {
        Error_Handler();
    }
    __HAL_DMA_DISABLE_IT(rs422_huart->hdmarx,DMA_IT_HT);//禁止半传输中断
}


void RS422::My_Encode_Callback(UART_HandleTypeDef *huart,uint16_t Size) //转发回调函数
{
    for(uint8_t i=0;i<rs422_num;i++) //判断是哪个回调函数然后去转发给对应的实例
    {
        if(rs422_list[i] != nullptr &&rs422_list[i]->rs422_huart == huart)
        {
            rs422_list[i]->Encode_Callback(huart,Size);
            return;
        }
    }
}


void RS422::My_Encode_ErrorCallback(UART_HandleTypeDef *huart)
{
    for(uint8_t i=0;i<rs422_num;i++)
    {
        RS422 *e = rs422_list[i];
        if(e == nullptr || e->rs422_huart != huart) continue;
        e->rs422.error = 3; // UART/DMA 通信 错误

        //HAL_UART_STATE_READY 接收模块空闲，可以启动新的接收
        if(huart->RxState != HAL_UART_STATE_READY) return;  // 接收仍在运行，不重启
        // 清除错误标志位，接收溢出 / 噪声错误 / 帧错误 / 奇偶校验错误
        __HAL_UART_CLEAR_FLAG(huart,UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
        __HAL_UART_SEND_REQ(huart,UART_RXDATA_FLUSH_REQUEST); // 丢弃残留数据

        // 重新启动接收
        if(HAL_UARTEx_ReceiveToIdle_DMA(huart,e->rs422.rx_buf,sizeof(e->rs422.rx_buf)) == HAL_OK)
        {
            __HAL_DMA_DISABLE_IT(huart->hdmarx,DMA_IT_HT);
        }
        else
        {
            e->rs422.error = 4; // 接收重启失败
        }

        return;
    }
}



void RS422::Encode_Callback(UART_HandleTypeDef *huart,uint16_t Size)
{      
    if(huart != rs422_huart) {return;}

    rs422.error = 0;

    rs422.rcv_cnt++;

    HAL_UARTEx_ReceiveToIdle_DMA(rs422_huart,rs422.rx_buf,sizeof(rs422.rx_buf)); //重新开启接收中断
    __HAL_DMA_DISABLE_IT(rs422_huart->hdmarx,DMA_IT_HT); //禁止半传输中断
}




void RS422::rs422_send_data(uint8_t *data, uint16_t len)
{
    // if (motor_config != &M1_PWM) return; //只对M1_PWM发送请求
    if (data == nullptr || len == 0) return;
    HAL_UART_Transmit_DMA(rs422_huart,data,len);
}


void RS422::rs422_read_data(uint8_t *data, uint16_t len) //读422数据
{
    if (data == nullptr || len == 0) return;

    memcpy(data, rs422.rx_buf, len);

}



