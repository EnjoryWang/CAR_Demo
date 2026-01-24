#include "usart.h"
#include"main.h"
#include "string.h"
#include "stdio.h"
#include "motor_control.h"

extern UART_HandleTypeDef huart1;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
    {
       uint8_t rx_buffer[sizeof(USART1_Data.length)];
       HAL_UART_Receive_IT(&huart1, rx_buffer, sizeof(rx_buffer));
       memset(rx_buffer, 0, sizeof(rx_buffer));
       Data_Proccess((char*)rx_buffer);
       HAL_UART_Receive_DMA(&huart1, rx_buffer, strlen((char*)rx_buffer));
        // Handle USART1 receive complete interrupt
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
else
{
    HAL_UART_Transmit_DMA(&huart1, (uint8_t *)"Unknown Command\r\n", strlen("Unknown Command\r\n"));
    // Handle unknown command
}
}
