/*
 * can.c
 *
 *  Created on: Jul 30, 2025
 *      Author: User
 */
#include <string.h>
#include "stm32f4xx.h"
#include "stm32f4xx_hal_rcc.h"
#include "app_threadx.h"
#include "iodefine.h"

#include "can.h"

// オープン関数
UINT can_open(CAN_CH ch, UINT bit_rate)
{
	return TX_SUCCESS;
}

// メールボックス設定
UINT can_set_mailbox(CAN_CH ch, CAN_COMMON_RX_MAILBOX_INFO *mailbox_info)
{
	return TX_SUCCESS;
	
}

// 開始関数
UINT can_start(CAN_CH ch)
{
	return TX_SUCCESS;
}

// 停止関数
UINT can_stop(CAN_CH ch)
{
	return TX_SUCCESS;
}

// スリープ関数
UINT can_sleep(CAN_CH ch)
{
	return TX_SUCCESS;
}

// 送信関数
UINT can_send(CAN_CH ch, UINT mbx_id, CAN_COMMON_FRAME_TYPE frame_type, UINT can_id, UCHAR *data, UCHAR size)
{
	return TX_SUCCESS;
}

// 受信データチェック
UINT can_rx_check(CAN_CH ch, UCHAR *p_ret)
{
	return TX_SUCCESS;
}

// 受信関数
UINT can_recv(CAN_CH ch, UINT mbx_id, UINT *p_can_id, UCHAR *p_data, UCHAR *p_size)
{
	return TX_SUCCESS;
}

// 状態取得関数
UINT can_get_status(CAN_CH ch, UINT *p_sts)
{
	return TX_SUCCESS;
}
