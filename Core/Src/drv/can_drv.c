/*
 * can_drv_.c
 *
 *  Created on: 2025/7/22
 *      Author: ronald
 */
#include <string.h>
#include <stdlib.h>
#include "app_threadx.h"
#include "console.h"
#include "can_common.h"
#include "mcp2515.h"
#include "can.h"

#include "can_drv.h"

// 状態
#define ST_UNINITIALIZED	(0)		// 未初期化
#define ST_INITIALIZED		(1)		// 初期化
#define ST_OPENED			(2)		// オープン済み
#define ST_START			(3)		// 開始状態
#define ST_MAX				(4)

// CHタイプ
typedef enum {
	CAN_DRV_CH_TYPE_INTERNAL = 0,	// 内部CAN
	CAN_DRV_CH_TYPE_EXTERNAL_1,		// 外部CAN(MCP2515)
//	CAN_DRV_CH_TYPE_EXTERNAL_2,		// 外部CAN(その他)
	CAN_DRV_CH_TYPE_MAX,
} CAN_DRV_CH_TYPE;

// CANIFリスト
typedef struct {
	CAN_DRV_OPEN			open;
	CAN_DRV_SET_MAILBOX		set_mailbox;
	CAN_DRV_START			start;
	CAN_DRV_STOP			stop;
	CAN_DRV_SLEEP			sleep;
	CAN_DRV_SEND			send;
	CAN_DRV_RX_CHECK		rx_check;
	CAN_DRV_RECV			recv;
	CAN_DRV_GET_STATUS		get_status;
} CAN_DRV_FUNC_LIST;

// 内部CANIFテーブル
const CAN_DRV_FUNC_LIST in_func_info = {
	can_open,
	can_set_mailbox,
	can_start,
	can_stop,
	can_sleep,
	can_send,
	can_rx_check,
	can_recv,
	can_get_status
};

// 外部CANIFテーブル
const CAN_DRV_FUNC_LIST ex_func_info = {
	mcp2515_dev_open,
	mcp2515_dev_set_mailbox,
	mcp2515_dev_start,
	mcp2515_dev_stop,
	mcp2515_dev_sleep,
	mcp2515_dev_send,
	mcp2515_dev_rx_check,
	mcp2515_dev_get_rx_data,
	mcp2515_dev_get_status,
};

// CANIFテーブル
const CAN_DRV_FUNC_LIST *can_drv_func_list_tbl[CAN_DRV_CH_TYPE_MAX] = {
	&in_func_info,
	&ex_func_info,
};

// chタイプ
typedef struct {
	CAN_DRV_CH_TYPE		type;		// chタイプ
	UCHAR				ch;			// 物理チャネル
	UINT			bit_rate;	// ビットレート
} CAN_DRV_CH_INFO;

// チャネルタイプテーブル
static const CAN_DRV_CH_INFO can_drv_ch_info[CAN_DRV_CH_MAX] = {
//	type							periferal_ch	bit_rate
	{CAN_DRV_CH_TYPE_INTERNAL,		CAN_CH_1,		250*1000},	// CAN_DRV_CH_1
	{CAN_DRV_CH_TYPE_EXTERNAL_1,	MCP2515_DEV_1,  250*1000},	// CAN_DRV_CH_2
//	{CAN_DRV_CH_TYPE_INTERNAL,		CAN_CH_2,  		250*1000},	// CAN_DRV_CH_3
};

// 制御用ブロック
typedef struct {
	CAN_DRV_CH		ch;			// チャネル	
	UINT		state;		// 状態
} CAN_DRV_CTL;
static CAN_DRV_CTL can_drv_ctl[CAN_DRV_CH_MAX];
#define get_myself(ch) (&can_drv_ctl[ch])

// 初期化
void can_drv_init(void)
{
	CAN_DRV_CTL *this;
	CAN_DRV_CH ch;
	
	// 状態を更新
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// コンテキスト取得
		this = get_myself(ch);
		// コンテキスト初期化
		memset(this, 0, sizeof(CAN_DRV_CTL));
		// チャネルセット
		this->ch = ch;
		// 状態の更新
		this->state = ST_INITIALIZED;
	}
}

// オープン
UINT can_drv_open(CAN_DRV_CH ch)
{
	CAN_DRV_CTL *this;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_OPEN open;
	UINT ercd;
	
	// パラメータチェック
	if (ch >= CAN_DRV_CH_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// 初期化してないならエラー返して終了
	if (this->state != ST_INITIALIZED) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// オープン関数取得
	open = can_drv_func_list_tbl[p_info->type]->open;
	
	// オープン実行
	ercd = open(p_info->ch, p_info->bit_rate);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_open failed\n");
		goto EXIT;
	}
	
	// 状態の更新
	this->state = ST_OPENED;
	
EXIT:
	return ercd;
}

// メールボックス設定
UINT can_drv_set_mailbox(CAN_DRV_CH ch, CAN_COMMON_RX_MAILBOX_INFO *p_mbx_info)
{
	CAN_DRV_CTL *this;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_SET_MAILBOX set_mailbox;
	UINT ercd;
	
	// パラメータチェック
	if (ch >= CAN_DRV_CH_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// 初期化してないならエラー返して終了
	if (this->state != ST_OPENED) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	set_mailbox = can_drv_func_list_tbl[p_info->type]->set_mailbox;
	
	// 開始実行
	ercd = set_mailbox(p_info->ch, p_mbx_info);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_set_mailbox failed\n");
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// 開始関数
UINT can_drv_start(CAN_DRV_CH ch)
{
	CAN_DRV_CTL *this;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_START start;
	UINT ercd;
	
	// パラメータチェック
	if (ch >= CAN_DRV_CH_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// 初期化してないならエラー返して終了
	if (this->state != ST_OPENED) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	start = can_drv_func_list_tbl[p_info->type]->start;
	
	// 開始実行
	ercd = start(p_info->ch);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_start failed\n");
		goto EXIT;
	}
	
	// 状態の更新
	this->state = ST_START;
	
EXIT:
	return ercd;
}

// 停止関数
UINT can_drv_stop(CAN_DRV_CH ch)
{
	CAN_DRV_CTL *this;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_STOP stop;
	UINT ercd;
	
	// パラメータチェック
	if (ch >= CAN_DRV_CH_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// 開始状態でないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	stop = can_drv_func_list_tbl[p_info->type]->stop;
	
	// 開始実行
	ercd = stop(p_info->ch);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_stop failed\n");
		goto EXIT;
	}
	
	// 状態の更新
	this->state = ST_OPENED;
	
EXIT:
	return ercd;
}

// スリープ関数
UINT can_drv_sleep(CAN_DRV_CH ch)
{
	CAN_DRV_CTL *this;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_SLEEP sleep;
	UINT ercd;
	
	// パラメータチェック
	if (ch >= CAN_DRV_CH_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// 開始状態でないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// スリープ関数取得
	sleep = can_drv_func_list_tbl[p_info->type]->sleep;
	
	// 開始実行
	ercd = sleep(p_info->ch);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_sleep failed\n");
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// 送信
UINT can_drv_send(CAN_DRV_CH ch, UINT mbx_id, CAN_COMMON_FRAME_TYPE frame_type, UINT can_id, UCHAR *p_data, UCHAR size)
{
	CAN_DRV_CTL *this ;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_SEND send;
	UINT ercd;
	
	// パラメータチェック
	if ((ch >= CAN_DRV_CH_MAX) || 
		(frame_type >= CAN_COMMON_FRAME_TYPE_MAX) ||
		(p_data == NULL) ||
		(size == 0)) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// オープンしてないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	send = can_drv_func_list_tbl[p_info->type]->send;
	
	// 送信
	ercd = send(p_info->ch, mbx_id, frame_type, can_id, p_data, size);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_send failed\n");
	}
	
	return ercd;
}

// 受信データチェック
UINT can_drv_rx_check(CAN_DRV_CH ch, UINT *p_ret)
{
	CAN_DRV_CTL *this ;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_RX_CHECK rx_check;
	UINT ercd;
	
	// パラメータチェック
	if ((ch >= CAN_DRV_CH_MAX) || 
		(p_ret == NULL)) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// オープンしてないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	rx_check = can_drv_func_list_tbl[p_info->type]->rx_check;
	
	// 受信
	ercd = rx_check(p_info->ch, p_ret);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_rx_check failed\n");
	}
	
	return ercd;
}

// 受信
UINT can_drv_recv(CAN_DRV_CH ch, UINT mbx_id, UINT *p_can_id, UCHAR *p_data, UCHAR *p_size)
{
	CAN_DRV_CTL *this ;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_RECV recv;
	UINT ercd;
	
	// パラメータチェック
	if ((ch >= CAN_DRV_CH_MAX) || 
		(p_can_id == NULL) ||
		(p_data == NULL) ||
		(p_size == NULL)) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// オープンしてないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	recv = can_drv_func_list_tbl[p_info->type]->recv;
	
	// 受信
	ercd = recv(p_info->ch, mbx_id, p_can_id, p_data, p_size);
	if ((ercd != TX_SUCCESS) && (ercd != TX_NO_EVENTS)) {
		// TX_NO_EVENTSはデータがないということなので、エラーではない
		console_printf("can_drv_recv failed\n");
	}
	
	return ercd;
}

// 状態
UINT can_drv_get_status(CAN_DRV_CH ch, UINT *p_sts)
{
	CAN_DRV_CTL *this ;
	const CAN_DRV_CH_INFO *p_info;
	CAN_DRV_GET_STATUS get_status;
	UINT ercd;
	
	// パラメータチェック
	if ((ch >= CAN_DRV_CH_MAX) || 
		(p_sts == NULL)) {
		return TX_OPTION_ERROR;
	}
	
	// コンテキスト取得
	this = get_myself(ch);
	
	// オープンしてないならエラー返して終了
	if (this->state != ST_START) {
		return TX_NO_INSTANCE;
	}
	
	// チャネルタイプ取得
	p_info = &(can_drv_ch_info[ch]);
	
	// 開始関数取得
	get_status = can_drv_func_list_tbl[p_info->type]->get_status;
	
	// 状態取得
	ercd = get_status(p_info->ch, p_sts);
	if (ercd != TX_SUCCESS) {
		console_printf("can_drv_get_status failed\n");
	}
	
	return ercd;
}
