#include "usart.h"
#include "main.h"
#include "string.h"
#include "stdio.h"
#include "motor_control.h"
//extern UART_HandleTypeDef huart1;

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance == USART1)
    {
        char cmd_buffer[255+ 1] = {0}; // +1 for null terminator
				memset(cmd_buffer,0,sizeof(cmd_buffer));
        memcpy(cmd_buffer,huart->pRxBuffPtr, Size);

        // Process the received command
        Data_Proccess(cmd_buffer);
				memset(huart->pRxBuffPtr,0,256);
        HAL_UART_DMAStop(huart);
        // Restart reception for next command
        HAL_UARTEx_ReceiveToIdle_DMA(huart, huart->pRxBuffPtr, 256);
        __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT);
    }
}

void Data_Proccess(char* cmd)
{
    USART_Def USART1_Data;
char* temp_data=cmd;
while(*temp_data==' ')
temp_data++;

if(sscanf(cmd,"Translation_Left %hu",&USART1_Data.data)==1)
{
//    const uint16_t speed = USART1_Data.data;
    Translation_Left(USART1_Data.data);
    // Process SET DIRECTION command
}
else if(sscanf(cmd,"Translation_Right %hu",&USART1_Data.data)==1)
{
    Translation_Right(USART1_Data.data);    
    // Process SET DIRECTION command
    
}
else if(strcmp(cmd,"STOP")==0)
{
    Stop_Movement();
    // Process STOP command
}
else if(strcmp(cmd,"START")==0)
{
    Move_Forward(500);  
    // Process START command
}   
else if(sscanf(cmd,"Turn_Left %hu",&USART1_Data.data)==1)
{

    Turn_Left(USART1_Data.data);
    // Process TURN LEFT command
}
else if(sscanf(cmd,"Turn_Right %hu",&USART1_Data.data)==1)
{
    Turn_Right(USART1_Data.data);
    // Process TURN RIGHT command
}
else if(sscanf(cmd,"Backward %hu",&USART1_Data.data)==1)
{
    Move_Backward(USART1_Data.data);
    // Process BACKWARD command
}
else if(sscanf(cmd,"Forward %hu",&USART1_Data.data)==1)
{
    Move_Forward(USART1_Data.data);
}
}

