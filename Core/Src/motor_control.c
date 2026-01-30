#include "motor_control.h"
#include "stdio.h"
#include "stm32f1xx_hal.h"
#include "usart.h"

HAL_StatusTypeDef MotorControl_SetSpeed(TIM_HandleTypeDef* htim, uint32_t Channel, uint16_t speed)
{

    
    //1. 参数校验（避免非法输入）
    if(htim == NULL) return HAL_ERROR;

    if(!(Channel == TIM_CHANNEL_1 || Channel == TIM_CHANNEL_2 || 
         Channel == TIM_CHANNEL_3 || Channel == TIM_CHANNEL_4))
    {
        return HAL_ERROR;
    }
    // 限制speed不超过最大CCR值,speed范围0~PWM_MAX_CCR(不再换算了)
    if(speed > PWM_MAX_CCR) speed = PWM_MAX_CCR;

    // 2. PWM输出逻辑（speed=0时停止，非0时启动并设置CCR）
    if(speed == 0)
    {
        HAL_TIM_PWM_Stop(htim, Channel);
        __HAL_TIM_SET_COMPARE(htim, Channel, 0);
    }
    else
    {
        HAL_StatusTypeDef status = HAL_TIM_PWM_Start(htim, Channel);
        // if(status != HAL_OK) return status;
        __HAL_TIM_SET_COMPARE(htim, Channel, speed);
    }

    return HAL_OK;
}


void Turn_Left(uint16_t speed)
{
    // 限幅速度
    volatile uint16_t temp=speed;
    if(temp > PWM_MAX_CCR) temp = PWM_MAX_CCR;

    // 左前电机：反转（若有方向引脚需加GPIO控制，此处先设为speed，反转可调整为PWM_MAX_CCR - speed）
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, temp);  // 置0通道清零
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, 0); // 反转：可根据硬件调整为PWM_MAX_CCR - temp
    // 左后电机：反转
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, 0);

    // 右前电机：正转
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, temp);
    // 右后电机：正转
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, temp);

}



void Turn_Right(uint16_t speed)
{
    // 限幅速度
    volatile uint16_t temp=speed;
    if(temp > PWM_MAX_CCR) temp = PWM_MAX_CCR;

    // 左前电机：正转
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, temp);
    // 左后电机：正转
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, temp);

    // 右前电机：反转
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, 0); // 反转：可调整为PWM_MAX_CCR - temp

    // 右后电机：反转
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, 0);
}



void Move_Forward(uint16_t speed)
{
    volatile uint16_t temp=speed;
    if(temp > PWM_MAX_CCR) temp = PWM_MAX_CCR;

    // 左前电机：正转
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, temp);
    // 右前电机：正转
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, temp);

    // 左后电机：正转
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, temp);

    // 右后电机：正转
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, temp);
}


void Move_Backward(uint16_t speed)
{
    volatile uint16_t temp=speed;
     if(temp > PWM_MAX_CCR) temp = PWM_MAX_CCR;

    // 左前电机：反转
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, 0); // 反转：可调整为PWM_MAX_CCR - temp
    // 右前电机：反转
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, 0);

    // 左后电机：反转
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, 0);

    // 右后电机：反转
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, temp);
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, 0);
}



void Translation_Left(uint16_t speed)
{
    volatile uint16_t temp=speed;
     if(temp > PWM_MAX_CCR){
			 temp = PWM_MAX_CCR;
		 }


    // 左前电机：反转
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, temp);
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, 0); // 反转：PWM_MAX_CCR - temp

    // 右前电机：正转
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, 0);
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, temp);

    // 左后电机：正转
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, 0);
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, temp);

    // 右后电机：反转
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, temp);
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, 0); // 反转：PWM_MAX_CCR - temp
}


void Translation_Right(uint16_t speed)
{
    volatile uint16_t temp=speed;
     if(temp > PWM_MAX_CCR) temp = PWM_MAX_CCR;

    // 左前电机：反转
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, 0);
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, temp); // 反转：PWM_MAX_CCR - temp

    // 右前电机：正转
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, temp);
    __HAL_TIM_SET_COMPARE(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, 0);

    // 左后电机：反转
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, temp);
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, 0);

    // 右后电机：正转
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, 0);
    __HAL_TIM_SET_COMPARE(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, temp);

}
void Stop_Movement(void)
{
     // 左前电机停止
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_PWM_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_LEFT_TIM, MOTOR_FRONT_LEFT_ZERO_CH, 0);

    // 右前电机停止
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_PWM_CH, 0);
    MotorControl_SetSpeed(MOTOR_FRONT_RIGHT_TIM, MOTOR_FRONT_RIGHT_ZERO_CH, 0);

    // 左后电机停止
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_PWM_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_LEFT_TIM, MOTOR_REAR_LEFT_ZERO_CH, 0);

    // 右后电机停止
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_PWM_CH, 0);
    MotorControl_SetSpeed(MOTOR_REAR_RIGHT_TIM, MOTOR_REAR_RIGHT_ZERO_CH, 0);
}
