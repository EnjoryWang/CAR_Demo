#ifndef USART_H
#define USART_H

#define UART_BUFFER_SIZE 256  
#include "stdint.h"

typedef struct {
    uint16_t buffer;
    uint8_t length;
    uint16_t data;
    uint8_t speed;
} USART_Def;
void Data_Proccess(char* cmd);
extern USART_Def USART1_Data;

#endif // USART_H
