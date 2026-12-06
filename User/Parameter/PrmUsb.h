/****************************************************************************
 * USB 命令层：轴/模块检查、INFO/连续读/写RAM编码、统一错误应答。
 * 不接触 USB 端点，经公共服务读写参数，不改变中断状态。
 ****************************************************************************/
#ifndef PRM_USB_H
#define PRM_USB_H

#include "PrmUsbProtocol.h"

/* 当前单轴设备的 USB 逻辑地址；不是 EtherCAT 站地址，也不是 CAN SA。
 * 00 仅供请求广播使用，本机实际地址必须为 1..255。
 */
#ifndef PRM_USB_AXIS_ADDRESS
#define PRM_USB_AXIS_ADDRESS 1U
#endif
#if (PRM_USB_AXIS_ADDRESS < 1U) || (PRM_USB_AXIS_ADDRESS > 255U)
#error PRM_USB_AXIS_ADDRESS_must_be_1_to_255
#endif

/* 返回 1 表示应答已准备，0 表示非本轴请求，保持静默。
 * Request.Length 为线上长度，Response.Length 为未补齐的业务长度。
 */
uint8_t PrmUsbHandle(const PRM_USB_FRAME *pRequest, PRM_USB_FRAME *pResponse);

#endif /* PRM_USB_H */
