#ifndef __MOTOR_CONTROL_H
#define __MOTOR_CONTROL_H
#include "stm32f1xx_hal.h"
#include "stdint.h"
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

// 左前电机
#define MOTOR_FRONT_LEFT_PWM_CH    TIM_CHANNEL_1
#define MOTOR_FRONT_LEFT_ZERO_CH   TIM_CHANNEL_2
#define MOTOR_FRONT_LEFT_TIM       &htim2
// 右前电机
#define MOTOR_FRONT_RIGHT_PWM_CH   TIM_CHANNEL_3
#define MOTOR_FRONT_RIGHT_ZERO_CH  TIM_CHANNEL_4
#define MOTOR_FRONT_RIGHT_TIM      &htim2
// 左后电机
#define MOTOR_REAR_LEFT_PWM_CH     TIM_CHANNEL_1
#define MOTOR_REAR_LEFT_ZERO_CH    TIM_CHANNEL_2
#define MOTOR_REAR_LEFT_TIM        &htim3
// 右后电机
#define MOTOR_REAR_RIGHT_PWM_CH    TIM_CHANNEL_3
#define MOTOR_REAR_RIGHT_ZERO_CH   TIM_CHANNEL_4
#define MOTOR_REAR_RIGHT_TIM       &htim3

#define PWM_MAX_CCR  999

typedef struct{
    uint16_t front_left_speed;
    uint16_t front_right_speed;
    uint16_t rear_left_speed;
    uint16_t rear_right_speed;
} MotorControl_TypeDef;

HAL_StatusTypeDef MotorControl_SetSpeed(TIM_HandleTypeDef* htim, uint32_t Channel, uint16_t speed);
void Turn_Left(uint16_t speed);
void Turn_Right(uint16_t speed);
void Move_Forward(uint16_t speed);
void Move_Backward(uint16_t speed);
void Translation_Left(uint16_t speed);
void Translation_Right(uint16_t speed);
void Stop_Movement(void);

#endif // __MOTOR_CONTROL_H
