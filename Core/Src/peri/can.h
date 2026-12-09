/*
 * can.h
 *
 *  Created on: Jul 30, 2025
 *      Author: User
 */

#ifndef SRC_PERI_CAN_H_
#define SRC_PERI_CAN_H_

#include "can_common.h"

typedef enum {
	CAN_CH_1 = 0,
	CAN_CH_2,
	CAN_CH_MAX,
} CAN_CH;

extern UINT can_open(CAN_CH ch, UINT bit_rate);																						// オープン関数
extern UINT can_set_mailbox(CAN_CH ch, CAN_COMMON_RX_MAILBOX_INFO *mailbox_info);														// メールボックス設定
extern UINT can_start(CAN_CH ch);																										// 開始関数
extern UINT can_stop(CAN_CH ch);																										// 停止関数
extern UINT can_sleep(CAN_CH ch);																										// スリープ関数
extern UINT can_send(CAN_CH ch, UINT mbx_id, CAN_COMMON_FRAME_TYPE frame_type, UINT can_id, UCHAR *data, UCHAR size);		// 送信関数
extern UINT can_rx_check(CAN_CH ch, UCHAR *p_ret);																					// 受信チェック
extern UINT can_recv(CAN_CH ch, UINT mbx_id, UINT *p_can_id, UCHAR *p_data, UCHAR *p_size);									// 受信関数
extern UINT can_get_status(CAN_CH ch, UINT *p_sts);																			// 状態取得関数

#endif /* SRC_PERI_CAN_H_ */
