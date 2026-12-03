/*
 * usart_drv.c
 *
 *  Created on: 2024/10/14
 *      Author: user
 */
#include <string.h>
#include <stdio.h>
#include "app_threadx.h"
#include "osal.h"
#include "usart_drv.h"
#include "usart.h"

// 状態
#define ST_INIT		(0)		// 初期状態
#define ST_CLOSE	(1)		// クローズ状態
#define ST_OPEN		(2)		// オープン状態

// マクロ
#define SLEEP_TIME	(10)	// スリープ時間[ms]

// イベント種類
#define EVENT_TYPE_SEND		(0)
#define EVENT_TYPE_RECV		(1)
#define EVENT_TYPE_MAX		(2)

// イベント
#define UART_DRV_SEND_DONE	(0x00000001)
#define UART_DRV_RECV_DONE	(0x00000002)

// 制御ブロック
typedef struct {
	UINT			status;
	UCHAR			flg_id[EVENT_TYPE_MAX];
} USART_DRV_CB;
static USART_DRV_CB usart_drv_cb[USART_DRV_DEV_MAX];
#define get_myself(dev)	(&usart_drv_cb[dev])

// USART情報
typedef struct {
	USART_CH		ch;			// チャネル
	USART_OPEN_PAR	open_par;	// オープンパラメータ
} USART_DEV_INFO;

static const USART_DEV_INFO usart_info_tbl[USART_DRV_DEV_MAX] = {
	{USART_CH_4, {USART_LEN_8, USART_STOPBIT_1, USART_PARITY_DISABLE, 115200}},
};

// 受信コールバック
void usart_recv_callback(USART_CH ch, void* p_ctx)
{
	USART_DRV_CB *this = (USART_DRV_CB*)p_ctx;
	
	// イベント送信
	osal_event_flags_set(this->flg_id[EVENT_TYPE_RECV], UART_DRV_RECV_DONE, TX_OR);
}

// 送信コールバック
void usart_send_callback(USART_CH ch, void* p_ctx)
{
	USART_DRV_CB *this = (USART_DRV_CB*)p_ctx;
	
	// イベント送信
	osal_event_flags_set(this->flg_id[EVENT_TYPE_SEND], UART_DRV_SEND_DONE, TX_OR);
}

// エラーコールバック
void usart_err_callback(USART_CH ch, void* p_ctx)
{
	USART_DRV_CB *this = (USART_DRV_CB*)p_ctx;
	
}

// 初期化
UINT usart_drv_init(void)
{
	USART_DRV_CB *this;
	USART_DRV_DEV dev;
	char str[16];
	UINT ercd;
	
	// 初期化
	for (dev = 0; dev < USART_DRV_DEV_MAX; dev++) {
		// 制御ブロックを取得
		this = get_myself(dev);
		// 初期化
		memset(this, 0, sizeof(USART_DRV_CB));
		// フラグID取得
		sprintf(str, "usart_snd_drv_%d", dev);
		if ((ercd = osal_event_flags_create(&(this->flg_id[EVENT_TYPE_SEND]), str)) != TX_SUCCESS) {
			break;
		}
		sprintf(str, "usart_rcv_drv_%d", dev);
		if ((ercd = osal_event_flags_create(&(this->flg_id[EVENT_TYPE_RECV]), str)) != TX_SUCCESS) {
			break;
		}
		// 状態をクローズ状態に更新
		this->status = ST_CLOSE;
	}
	
	return ercd;
}

// オープン
UINT usart_drv_open(USART_DRV_DEV dev)
{
	USART_DRV_CB *this;
	const USART_DEV_INFO *p_info;
	UINT ercd;
	
	// パラメータチェック
	if (dev >= USART_DRV_DEV_MAX) {
		return TX_OPTION_ERROR;
	}
	
	// 制御ブロック取得
	this = get_myself(dev);
	
	// クローズ状態でなければ終了
	if (this->status != ST_CLOSE) {
		return TX_OPTION_ERROR;
	}
	
	// USART情報取得
	p_info = &usart_info_tbl[dev];
	
	// オープン
	if ((ercd = usart_open(p_info->ch, &(p_info->open_par), usart_send_callback, usart_recv_callback, usart_err_callback, this)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// 状態を更新
	this->status = ST_OPEN;
	
EXIT:
	return ercd;
}

// 送信
INT usart_drv_send(USART_DRV_DEV dev, UCHAR *p_data, UINT size, INT tmout)
{
	USART_DRV_CB *this;
	const USART_DEV_INFO *p_info;
	INT ercd;
	UINT cnt = 0;
	ULONG evt;
	
	// パラメータチェック
	if (dev >= USART_DRV_DEV_MAX) {
		return -1;
	}
	if (p_data == NULL) {
		return -1;
	}
	
	// 制御ブロック取得
	this = get_myself(dev);
	
	// クローズ状態でなければ終了
	if (this->status != ST_OPEN) {
		return -1;
	}
	
	// USART情報取得
	p_info = &usart_info_tbl[dev];
	
	while(1) {
		// 送信
		if ((ercd = usart_send(p_info->ch, p_data, size)) < 0) {
			goto EXIT;
		} else {
			// 送信できたサイズ分だけ更新
			p_data += ercd;
			size -= ercd;
			cnt += ercd;
			
			// 全データ送信完了
			if (size == 0) {
				ercd = cnt;
				break;
				
			// 送信を待たない
			} else if (tmout == 0) {
				ercd = cnt;
				break;
				
			// 全部送信できていないから待つ場合
			} else if (tmout > 0) {
				// いったんウェイト
				osal_event_flags_get(this->flg_id[EVENT_TYPE_SEND], UART_DRV_SEND_DONE, TX_OR_CLEAR, &evt,  SLEEP_TIME);
				tmout -= SLEEP_TIME;
				// タイムアウト発生
				if (tmout < 0) {
					ercd = cnt;
					break;
				}
				
			} else {
				// 何もしない
			}
		}
		
	}
	
EXIT:
	
	return ercd;
}

// 受信
INT usart_drv_recv(USART_DRV_DEV dev, UCHAR *p_data, UINT size, INT tmout)
{
	USART_DRV_CB *this;
	const USART_DEV_INFO *p_info;
	INT ercd;
	UINT cnt = 0;
	ULONG evt;
	
	// パラメータチェック
	if (dev >= USART_DRV_DEV_MAX) {
		return -1;
	}
	if (p_data == NULL) {
		return -1;
	}
	
	// 制御ブロック取得
	this = get_myself(dev);
	
	// クローズ状態でなければ終了
	if (this->status != ST_OPEN) {
		return -1;
	}
	
	// USART情報取得
	p_info = &usart_info_tbl[dev];
	
	while(1) {
		// 送信
		if ((ercd = usart_recv(p_info->ch, p_data, size)) < 0) {
			goto EXIT;
		} else {
			// 受信できたサイズ分だけ更新
			p_data += ercd;
			size -= ercd;
			cnt += ercd;
			
			// 全データ受信完了
			if (size == 0) {
				ercd = cnt;
				break;
				
			// 受信を待たない
			} else if (tmout == 0) {
				ercd = cnt;
				break;
				
			// 全部送信できていないから待つ場合
			} else if (tmout > 0) {
				// いったんウェイト
				osal_event_flags_get(this->flg_id[EVENT_TYPE_RECV], UART_DRV_RECV_DONE, TX_OR_CLEAR, &evt, SLEEP_TIME);
				tmout -= SLEEP_TIME;
				// タイムアウト発生
				if (tmout < 0) {
					ercd = cnt;
					break;
				}
				
			} else {
				// 何もしない
			}
		}
		
	}
	
EXIT:
	
	return ercd;
	
}
