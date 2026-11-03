/****************************************************************************
 * USB CDC 适配
 * 主循环调用；一次最多收 32 字节或发一个 64 字节端点包。
 * 长响应分多次发送，但始终只是一帧协议应答。
 ****************************************************************************/
#include "PrmUsbVcom.h"
#include "PrmUsb.h"
#include "PrmMonitor.h"
#include <DAVE.h>

#define PRM_USB_RX_BUDGET 32U
#define PRM_USB_PACKET_BYTES 64U

static volatile uint32_t PrmUsbMilliseconds;
static PRM_USB_PARSER PrmUsbParser;
static PRM_USB_FRAME PrmUsbRequest;
static PRM_USB_FRAME PrmUsbResponse;
static uint8_t PrmUsbTxData[PRM_USB_MAX_FRAME];
static uint16_t PrmUsbTxLength;
static uint16_t PrmUsbTxOffset;

/* 端点忙则立即返回，下次循环继续；不用会等待端点的 SendData/Flush。 */
static void prmUsbVcomTransmit(void)
{
    uint16_t Sent = 0U;

    Endpoint_SelectEndpoint(USBD_VCOM_cdc_interface.Config.DataINEndpoint.Address);
    if (!Endpoint_IsINReady() || !Endpoint_IsReadWriteAllowed())
    {
        return;
    }

    while ((PrmUsbTxOffset < PrmUsbTxLength) && (Sent < PRM_USB_PACKET_BYTES) &&
           Endpoint_IsReadWriteAllowed())
    {
        Endpoint_Write_8(PrmUsbTxData[PrmUsbTxOffset]);
        ++PrmUsbTxOffset;
        ++Sent;
    }
    if (Sent != 0U)
    {
        Endpoint_ClearIN();
    }
}

void PrmUsbVcomTick1ms(void)
{
    ++PrmUsbMilliseconds;
    PrmMonitorTick1ms();
}

void PrmUsbVcomTask(void)
{
    uint16_t Budget;
    int8_t Byte;

    if (!USBD_VCOM_IsEnumDone())
    {
        PrmUsbProtocolReset(&PrmUsbParser);
        PrmUsbTxLength = 0U;
        PrmUsbTxOffset = 0U;
        return;
    }

    /* 先发送已有响应，避免后续请求覆盖尚未发完的协议帧。 */
    if (PrmUsbTxOffset < PrmUsbTxLength)
    {
        prmUsbVcomTransmit();
        return;
    }

    for (Budget = 0U; Budget < PRM_USB_RX_BUDGET; ++Budget)
    {
        if ((USBD_VCOM_BytesReceived() == 0U) ||
            (USBD_VCOM_ReceiveByte(&Byte) != USBD_VCOM_STATUS_SUCCESS))
        {
            break;
        }
        if (PrmUsbProtocolFeed(&PrmUsbParser, (uint8_t)Byte, PrmUsbMilliseconds,
                               &PrmUsbRequest) == 0U)
        {
            continue;
        }
        if (PrmUsbHandle(&PrmUsbRequest, &PrmUsbResponse) != 0U)
        {
            PrmUsbTxLength = PrmUsbProtocolEncode(&PrmUsbResponse, PrmUsbTxData,
                                                 sizeof(PrmUsbTxData));
            PrmUsbTxOffset = 0U;
            break;                            /* 下次循环才尝试发送 */
        }
    }
}
