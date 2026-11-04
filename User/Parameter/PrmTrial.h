/*
 * 历史试运行流程的类型和入口，对应PrmTrial.c。
 * 已接入参数服务和主循环；CAN/USB运动执行经过CiA402本地周期与现有抱闸管理器。
 */
#ifndef PRM_TRIAL_H
#define PRM_TRIAL_H

#include <stdint.h>
#include "PrmAccess.h"

/* 0x5000来源值；CAN=1、USB=3均为本地控制来源；试运行只写RAM。 */
typedef enum
{
    PRM_TRIAL_AUTHORITY_CAN = 1U,
    PRM_TRIAL_AUTHORITY_USB = 3U
} PRM_TRIAL_AUTHORITY_E;

/* 0x5100：试运行模式。 */
typedef enum
{
    PRM_TRIAL_MODE_NONE = 0U,
    PRM_TRIAL_MODE_JOG = 1U,
    PRM_TRIAL_MODE_PTP = 2U
} PRM_TRIAL_MODE_E;

/* 0x5101：命令被取走后清零。JOG用方向控制，只有PTP使用START。 */
typedef enum
{
    PRM_TRIAL_COMMAND_NONE = 0U,
    PRM_TRIAL_COMMAND_APPLY = 1U,    /* 可选的参数检查，不建立另一份配置 */
    PRM_TRIAL_COMMAND_ENABLE = 2U,
    PRM_TRIAL_COMMAND_DISABLE = 3U,
    PRM_TRIAL_COMMAND_START = 4U,
    PRM_TRIAL_COMMAND_STOP = 5U
} PRM_TRIAL_COMMAND_E;

/* 0x5102：-1反转，0停车，1正转。 */
typedef enum
{
    PRM_TRIAL_JOG_DIRECTION_REVERSE = -1,
    PRM_TRIAL_JOG_DIRECTION_STOP = 0,
    PRM_TRIAL_JOG_DIRECTION_FORWARD = 1
} PRM_TRIAL_JOG_DIRECTION_E;

/* 0x5114：保持历史试运行状态编号。 */
typedef enum
{
    PRM_TRIAL_STATUS_INIT = 0U,          /* 未取得控制权或未选择模式 */
    PRM_TRIAL_STATUS_WAIT_PARAM = 1U,    /* 检查配置 */
    PRM_TRIAL_STATUS_WAIT_ENABLE = 2U,   /* 等待ENABLE */
    PRM_TRIAL_STATUS_ENABLING = 3U,      /* 等待实际使能 */
    PRM_TRIAL_STATUS_WAIT_MOTION = 4U,   /* 已使能，等待方向或START */
    PRM_TRIAL_STATUS_JOG_RUNNING = 5U,
    PRM_TRIAL_STATUS_PTP_RUNNING = 6U,
    PRM_TRIAL_STATUS_STOPPING = 7U,
    PRM_TRIAL_STATUS_FAULT = 8U
} PRM_TRIAL_STATUS_E;

/* 0x5118：保持历史试运行错误编号。 */
typedef enum
{
    PRM_TRIAL_ERROR_NONE = 0U,
    PRM_TRIAL_ERROR_NO_AUTHORITY = 1U,
    PRM_TRIAL_ERROR_MODE_INVALID = 2U,
    PRM_TRIAL_ERROR_COMMAND_INVALID = 3U,
    PRM_TRIAL_ERROR_DIRECTION = 4U,
    PRM_TRIAL_ERROR_HEARTBEAT = 5U,
    PRM_TRIAL_ERROR_MOTOR_FAULT = 6U,
    PRM_TRIAL_ERROR_ENABLE_TIMEOUT = 7U,
    PRM_TRIAL_ERROR_PARAMETER = 8U,
    PRM_TRIAL_ERROR_NOT_IMPLEMENTED = 9U /* 保留旧错误编号，本地运动已接入。 */
} PRM_TRIAL_ERROR_E;

/* 参数服务先检查类型/范围，再调用此函数检查试运行枚举和运行状态。
 * 来源和停机检查由PrmControl负责；失败时不修改参数或任务。
 */
PRM_ACCESS_STATUS PrmTrial_CheckWrite(uint16_t Index, const void *Value, uint16_t Length);

/* 上电后调用一次：清除运行请求，不自动使能。 */
void PrmTrial_Initialize(void);

/* 只由1ms任务调用，消费0x5101中的一次命令。 */
void PrmTrial_ControlCommand(void);

/* 0x5103成功写入后通知；相同值重复写入也算一次心跳。
 * 通信适配层需先核对请求来源与0x5000一致，不在读参数时调用。
 */
void PrmTrial_NotifyHeartbeatWrite(void);

/* 主循环在现有1ms事件中调用，不在USB收帧回调或控制中断中运行。
 * 随后由主循环调用CiA402_LocalControlCycle()，统一更新轴状态、抱闸请求和反馈。
 * 5115在真实使能完成后置1，失能交接期间保持，直至轴/电机/抱闸全部退出才清0。
 */
void PrmTrial_ControlTask1ms(void);

#endif /* PRM_TRIAL_H */
