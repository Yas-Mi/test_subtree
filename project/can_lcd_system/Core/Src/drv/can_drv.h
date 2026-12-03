/*
 * can_drv.h
 *
 *  Created on: 2024/3/3
 *      Author: ronald
 */

#ifndef CANH_DRV_H_
#define CANH_DRV_H_

// CH情報
typedef enum {
	CAN_DRV_CH_1 = 0,
	CAN_DRV_CH_2,
	CAN_DRV_CH_MAX,
} CAN_DRV_CH;

// メールボックスID
#define CAN_DRV_CH_1_TX_MAILBOX_0		(0)		// 未使用
#define CAN_DRV_CH_1_TX_MAILBOXMAX		(1)		// 未使用
#define CAN_DRV_CH_1_RX_MAILBOX_0		(0)		// 未使用
#define CAN_DRV_CH_1_RX_MAILBOX_1		(1)		// 未使用
#define CAN_DRV_CH_1_RX_MAILBOX_MAX		(2)		// 未使用
#define CAN_DRV_CH_2_TX_MAILBOX_0		(0)		// 送信メールボックス0
#define CAN_DRV_CH_2_TX_MAILBOX_1		(1)		// 送信メールボックス1
#define CAN_DRV_CH_2_TX_MAILBOX_2		(2)		// 送信メールボックス2
#define CAN_DRV_CH_2_TX_MAILBOX_MAX		(3)
#define CAN_DRV_CH_2_RX_MAILBOX_0		(0)		// 受信メールボックス0
#define CAN_DRV_CH_2_RX_MAILBOX_1		(1)		// 受信メールボックス1
#define CAN_DRV_CH_2_RX_MAILBOX_MAX		(2)

// CANIF
// 内蔵CANと外付けCANのインタフェースは以下に合わせること
typedef UINT (*CAN_DRV_OPEN)(UINT ch, UINT bit_rate);																					// オープン関数
typedef UINT (*CAN_DRV_SET_MAILBOX)(UINT ch, CAN_COMMON_RX_MAILBOX_INFO *mailbox_info);														// メールボックス設定
typedef UINT (*CAN_DRV_START)(UINT ch);																										// 開始関数
typedef UINT (*CAN_DRV_STOP)(UINT ch);																										// 停止関数
typedef UINT (*CAN_DRV_SLEEP)(UINT ch);																										// スリープ関数
typedef UINT (*CAN_DRV_SEND)(UINT ch, UINT mbx_id, CAN_COMMON_FRAME_TYPE frame_type, UINT can_id, UCHAR *data, UCHAR size);		// 送信関数
typedef UINT (*CAN_DRV_RX_CHECK)(UINT dev, UCHAR *p_ret);																					// 受信チェック
typedef UINT (*CAN_DRV_RECV)(UINT ch, UINT mbx_id, UINT *p_can_id, UCHAR *p_data, UCHAR *p_size);								// 受信関数
typedef UINT (*CAN_DRV_GET_STATUS)(UINT ch, UINT *p_sts);																			// 状態取得関数

// プロトタイプ
extern void can_drv_init(void);
extern UINT can_drv_open(CAN_DRV_CH ch);
extern UINT can_drv_set_mailbox(CAN_DRV_CH ch, CAN_COMMON_RX_MAILBOX_INFO *p_mbx_info);
extern UINT can_drv_start(CAN_DRV_CH ch);
extern UINT can_drv_stop(CAN_DRV_CH ch);
extern UINT can_drv_sleep(CAN_DRV_CH ch);
extern UINT can_drv_send(CAN_DRV_CH ch, UINT mbx_id, CAN_COMMON_FRAME_TYPE frame_type, UINT can_id, UCHAR *p_data, UCHAR size);
extern UINT can_drv_rx_check(CAN_DRV_CH ch, UINT *p_ret);
extern UINT can_drv_recv(CAN_DRV_CH ch, UINT mbx_id, UINT *p_can_id, UCHAR *p_data, UCHAR *p_size);
extern UINT can_drv_get_status(CAN_DRV_CH ch, UINT *p_sts);

extern void can_mng_set_cmd(void);

#endif /* CANH_DRV_H_ */
