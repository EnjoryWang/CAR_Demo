# 麦轮小车蓝牙串口控制系统 README
## 一、项目概述
本项目基于STM32F1系列单片机实现麦轮小车的蓝牙串口远程控制，通过手机蓝牙串口APP发送指令，单片机接收并解析指令后，驱动2块DRV8833电机驱动板控制4个麦轮电机完成**前进、后退、左转、右转、左平移、右平移、停止** 等运动动作。核心采用STM32 HAL库开发，结合PWM（电机调速）、USART+DMA（蓝牙串口通信，低CPU占用）技术，保证控制指令的实时性和稳定性。

### 核心特性
- 蓝牙串口通信：波特率9600，支持指令式控制，兼容主流手机蓝牙串口APP；
- 电机调速：基于TIM2/TIM3的PWM输出（72kHz频率），调速范围0~999（对应0~100%占空比）；
- 低资源占用：USART1接收采用DMA+Idle中断，避免CPU轮询占用；
- 鲁棒性设计：指令解析跳过空格、速度参数限幅、外设参数校验；
- 麦轮专属动作：支持左右平移（麦轮核心特性）+ 常规前进/后退/转弯。

## 二、硬件清单
| 硬件模块                | 数量 | 说明                                                                 |
|-------------------------|------|----------------------------------------------------------------------|
| STM32F103开发板（核心） | 1    | 推荐STM32F103C8T6最小系统板，提供TIM2/TIM3/PWM、USART1、DMA资源      |
| DRV8833电机驱动板       | 2    | 每块驱动2个直流电机，支持正反转/刹车，过流保护                       |
| 麦轮直流电机            | 4    | 麦轮小车专用电机，需匹配DRV8833电压/电流规格                         |
| 蓝牙串口模块（HC-05/06）| 1    | 串口透传模块，波特率9600，8N1格式                                    |
| 电源模块                | 1    | 为单片机（3.3V/5V）和电机（推荐5~12V）供电，需满足电机启动电流需求   |
| 麦轮小车底盘            | 1    | 适配4个麦轮的机械底盘                                               |
| 杜邦线/接线端子         | 若干 | 连接单片机、驱动板、蓝牙模块、电机                                   |

## 三、软件环境
1. 开发工具：STM32CubeMX / Keil MDK-ARM（V5）/VScode；
2. 固件库：STM32F1xx HAL库；
3. 辅助工具：
   - 串口调试助手（PC端，可选，用于测试指令）；
   - 手机蓝牙串口APP（如“蓝牙串口助手”“Serial Bluetooth Terminal”）；
   - ST-Link/V2（程序烧录+调试）。

## 四、代码架构与文件说明
### 1. 核心文件列表
| 文件路径       | 功能说明                                                                 |
|----------------|--------------------------------------------------------------------------|
| `main.c`       | 系统初始化（时钟、TIM/PWM、USART/DMA、GPIO）、主循环、外设初始化函数     |
| `usart.c`      | USART1 DMA接收回调、指令解析函数（Data_Proccess）、串口数据处理逻辑      |
| `motor_control.c` | 电机PWM控制核心函数、各运动动作（前进/后退/转弯/平移）的具体实现         |
| `usart.h`/`motor_control.h` | 对应.c文件的函数声明、宏定义、结构体定义                               |
| `main.h`       | STM32 HAL库外设配置头文件（自动生成）                                   |

### 2. 核心模块实现逻辑
#### （1）系统初始化（main.c）
- 时钟配置：HSE（外部晶振）+ PLL，系统时钟72MHz；
- TIM2/TIM3初始化：PWM模式，预分频器=0，周期=999（PWM频率=72MHz/(0+1)/(999+1)=72kHz）；
- USART1初始化：9600波特率，8位数据位，1位停止位，无校验，TX/RX+DMA模式；
- DMA初始化：启用DMA1_CH4（USART1_RX）、DMA1_CH5（USART1_TX），禁用半传输中断；
- PWM启动：初始化后启动TIM2/TIM3所有通道的PWM输出；
- USART1 DMA接收：启动`HAL_UARTEx_ReceiveToIdle_DMA`，接收缓冲区256字节，禁用半传输中断。

关键代码片段：
```c
// 启动PWM输出
HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

// 启动USART1 DMA+Idle接收
HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rx_buffer, sizeof(rx_buffer));
__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
```

#### （2）蓝牙串口通信（usart.c）
- 接收机制：USART1通过DMA接收数据，当串口Idle（空闲）时触发`HAL_UARTEx_RxEventCallback`回调；
- 数据处理：回调中拷贝接收缓冲区数据→解析指令→重启DMA接收（保证连续接收）；
- 指令解析：`Data_Proccess`函数跳过指令前空格，通过`sscanf`解析带参数指令（如`Forward 500`），`strcmp`解析无参数指令（如`STOP`），调用对应电机控制函数。

关键代码片段（指令解析）：
```c
if(sscanf(cmd,"Forward %hu",&USART1_Data.data)==1)
{
    Move_Forward(USART1_Data.data);
}
else if(strcmp(cmd,"STOP")==0)
{
    Stop_Movement();
}
// 其他指令（Backward/Turn_Left/Translation_Left等）逻辑类似
```

#### （3）电机控制（motor_control.c）
- 核心函数`MotorControl_SetSpeed`：参数校验（TIM句柄/通道合法性）、速度限幅（0~PWM_MAX_CCR）、PWM启停+占空比设置；
- 运动动作函数：通过控制4个电机的PWM占空比（正/反转逻辑）实现不同运动：
  - 前进：4个电机均正转；
  - 后退：4个电机均反转；
  - 左转：左电机反转、右电机正转；
  - 右转：左电机正转、右电机反转；
  - 左平移：左前/右后反转，右前/左后正转；
  - 右平移：左前/右后正转，右前/左后反转；
  - 停止：所有电机PWM占空比置0。

关键代码片段（PWM设置）：
```c
HAL_StatusTypeDef MotorControl_SetSpeed(TIM_HandleTypeDef* htim, uint32_t Channel, uint16_t speed)
{
    // 参数校验
    if(htim == NULL) return HAL_ERROR;
    if(!(Channel == TIM_CHANNEL_1 || Channel == TIM_CHANNEL_2 || 
         Channel == TIM_CHANNEL_3 || Channel == TIM_CHANNEL_4))
    {
        return HAL_ERROR;
    }
    // 速度限幅
    if(speed > PWM_MAX_CCR) speed = PWM_MAX_CCR;

    // PWM控制：speed=0停止，否则设置占空比并启动
    if(speed == 0)
    {
        HAL_TIM_PWM_Stop(htim, Channel);
        __HAL_TIM_SET_COMPARE(htim, Channel, 0);
    }
    else
    {
        HAL_TIM_PWM_Start(htim, Channel);
        __HAL_TIM_SET_COMPARE(htim, Channel, speed);
    }
    return HAL_OK;
}
```

## 五、支持的控制指令
### 1. 指令格式说明
- 指令为ASCII字符串，区分大小写（如`STOP`≠`stop`）；
- 带参数指令格式：`指令名 速度值`（速度值范围0~999，超出自动限幅为999）；
- 无参数指令：直接发送指令名即可；
- 指令前空格会被自动忽略（如`  Forward 500` ≡ `Forward 500`）。

### 2. 完整指令列表
| 指令                | 功能说明                     | 示例                |
|---------------------|------------------------------|---------------------|
| `Forward 速度值`    | 前进，速度=速度值            | `Forward 500`       |
| `Backward 速度值`   | 后退，速度=速度值            | `Backward 300`      |
| `Turn_Left 速度值`  | 左转，速度=速度值            | `Turn_Left 400`     |
| `Turn_Right 速度值` | 右转，速度=速度值            | `Turn_Right 600`    |
| `Translation_Left 速度值` | 左平移，速度=速度值       | `Translation_Left 200` |
| `Translation_Right 速度值` | 右平移，速度=速度值      | `Translation_Right 700` |
| `STOP`              | 停止所有电机运动             | `STOP`              |
| `START`             | 默认前进（速度500）          | `START`             |

## 六、硬件接线指南
### 1. 核心接线规则
| STM32引脚       | 连接目标                | 说明                                  |
|-----------------|-------------------------|---------------------------------------|
| USART1_TX（PA9）| 蓝牙模块RX引脚          | 串口数据发送（单片机→蓝牙）           |
| USART1_RX（PA10）| 蓝牙模块TX引脚         | 串口数据接收（蓝牙→单片机），需交叉连接 |
| TIM2_CH1~CH4    | DRV8833驱动板1的PWM输入 | 控制前左/前右/后左/后右电机的PWM调速  |
| TIM3_CH1~CH4    | DRV8833驱动板2的PWM输入 | （或根据实际电机分配调整）            |
| DRV8833 OUT1/OUT2 | 电机正/负极            | 每路PWM对应1个电机的正反转控制        |
| 蓝牙模块VCC/GND | 5V/GND                  | 匹配蓝牙模块供电电压（HC-05默认5V）   |
| DRV8833 VCC/GND | 电机电源/GND            | 建议5~12V，与电机额定电压匹配         |
| STM32 VCC/GND   | 3.3V/5V GND             | 单片机供电，需与蓝牙/驱动板共地       |

### 2. 接线注意事项
- 共地：STM32、蓝牙模块、DRV8833、电机电源必须共地，否则串口通信/电机控制异常；
- 电流：电机启动电流大，建议单独为电机供电（避免拉低单片机电压导致复位）；
- 电平：STM32 USART1为3.3V电平，蓝牙模块若为5V，需串接1kΩ电阻做电平匹配；
- 电机正反转：若运动方向与指令相反，交换DRV8833接电机的OUT1/OUT2引脚。

## 七、使用步骤
### 1. 代码编译与烧录
1. 打开STM32CubeIDE/Keil，导入项目工程；
2. 确认工程中`PWM_MAX_CCR`宏定义为999（与TIM周期一致）；
3. 编译工程，生成.hex/.bin文件；
4. 通过ST-Link将程序烧录到STM32开发板。

### 2. 硬件调试
1. 按“硬件接线指南”完成所有接线，检查无短路后上电；
2. 蓝牙模块进入配对模式（HC-05长按按键，指示灯快闪）；
3. 手机打开蓝牙，配对蓝牙模块（默认密码：1234/0000）。

### 3. 手机端控制
1. 打开蓝牙串口APP，连接已配对的蓝牙模块；
2. 在APP输入框中发送控制指令，示例：
   - 发送`Forward 500` → 小车以50%占空比前进；
   - 发送`Turn_Left 800` → 小车以80%占空比左转；
   - 发送`STOP` → 小车立即停止。

## 八、注意事项
1. 波特率匹配：蓝牙模块波特率必须设置为9600（与USART1一致），否则串口通信乱码；
2. 速度范围：指令中速度值建议0~999，超出后会被自动限幅为999；
3. 指令长度：单次发送的指令长度不超过255字节（接收缓冲区为256字节）；
4. 电机保护：避免电机长时间堵转（DRV8833过流保护会触发，需断电重启）；
5. 中断配置：确保DMA1_CH4/CH5中断已启用（代码中`HAL_NVIC_EnableIRQ`）；
6. 电源纹波：电机供电端建议并联1000μF电解电容，减少电源纹波干扰串口通信。

## 九、故障排查
### 1. 蓝牙连接失败
- 检查蓝牙模块供电是否正常（VCC/GND）；
- 确认蓝牙模块波特率为9600（可通过串口调试工具重新配置）；
- 手机蓝牙是否开启，模块是否处于配对模式。

### 2. 串口接收不到指令
- 检查USART1 RX/TX接线是否交叉（STM32 TX→蓝牙RX，STM32 RX→蓝牙TX）；
- 确认`HAL_UARTEx_ReceiveToIdle_DMA`已正确启动；
- 调试模式下查看DMA接收缓冲区是否有数据。

### 3. 电机不转
- 用示波器/万用表检测TIM2/TIM3 PWM引脚是否有波形输出；
- 检查DRV8833供电是否正常，ENABLE引脚是否接高电平；
- 调用`MotorControl_SetSpeed`时，确认TIM句柄和通道参数正确。

### 4. 运动方向错误
- 交换DRV8833接电机的OUT1/OUT2引脚；
- 修改`motor_control.c`中反转逻辑（将`temp`改为`PWM_MAX_CCR - temp`）。

### 5. PWM输出异常
- 检查TIM初始化参数（预分频器、周期）是否正确；
- 确认`HAL_TIM_PWM_Start`已调用对应TIM通道；
- 排查GPIO引脚是否配置为PWM输出模式（而非通用IO）。

## 十、扩展建议
1. 增加指令反馈：在`Data_Proccess`中添加串口回显（`HAL_UART_Transmit_DMA`），手机端可收到指令执行确认；
2. 调速优化：增加速度渐变（加减速）逻辑，避免电机启停冲击；
3. 模式扩展：添加定速/定距运动模式（结合编码器）；
4. 多指令支持：增加指令优先级、指令队列，支持连续指令执行；
5. 低功耗优化：空闲时降低系统时钟，或进入睡眠模式。


