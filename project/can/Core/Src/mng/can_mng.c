/*
 * can_mng.c
 *
 *  Created on: 2025/7/22
 *      Author: ronald
 */
#include <string.h>
#include <stdlib.h>
#include "stm32f4xx.h"
#include "app_threadx.h"
#include "osal.h"
#include "console.h"
#include "can_common.h"
#include "can_drv.h"

#include "can_mng.h"

// 状態
#define ST_UNINITIALIZED	(0)		// 未初期化
#define ST_INITIALIZED		(1)		// 初期化
#define ST_ACTIVE			(2)		// アクティブ
#define ST_MAX				(3)

// チャネル状態
#define CH_ST_TXERR_BMP		(1UL << 0)
#define CH_ST_RXERR_BMP		(1UL << 1)
#define CH_ST_BUSOFF_BMP	(1UL << 2)

// マクロ
#define CTRL_PERIOD			(100)	// 制御する周期
#define RX_PERIOD_CHECK	

// CANID情報
// 送信
#define SEND_CANID_0x100	(0x100)
#define SEND_CANID_0x101	(0x101)
#define SEND_CANID_0x102	(0x102)
#define SEND_CANID_0x103	(0x103)
#define SEND_CANID_0x104	(0x104)
#define SEND_CANID_0x105	(0x105)
#define SEND_CANID_0x106	(0x106)
#define SEND_CANID_0x107	(0x107)
#define SEND_CANID_0x108	(0x108)
#define SEND_CANID_0x109	(0x109)
// 受信
#define RECV_CANID_0x300	(0x300)
#define RECV_CANID_0x400	(0x400)
#define RECV_CANID_0x500	(0x500)
#define RECV_CANID_0x600	(0x600)
#define RECV_CANID_0x700	(0x700)

// イベント種類
#define EVENT_TYPE_LOCAL	(0)
#define EVENT_TYPE_SLEEP	(1)
#define EVENT_TYPE_MAX		(2)

// イベント
#define PERIODIC_EVENT		(0x01)
#define RECEIVED_EVENT		(0x02)
#define ACTIVE_EVENT		(0x04)
#define INACTIVE_EVENT		(0x08)
#define SLEEP_EVENT			(0x10)
#define ALL_EVENT			(PERIODIC_EVENT|RECEIVED_EVENT|ACTIVE_EVENT|INACTIVE_EVENT|SLEEP_EVENT)

// スリープ完了イベント
#define SLEEP_SET_OK		(0x01)
#define SLEEP_SET_NG		(0x02)

// イベント関数
typedef void (*EVENT_FUNC)(void);

// 送信用バッファ
UCHAR send_frame_1_buff[8];
UCHAR send_frame_2_buff[8];
UCHAR send_frame_3_buff[8];
UCHAR send_frame_4_buff[8];
UCHAR send_frame_5_buff[8];
UCHAR send_frame_6_buff[8];
UCHAR send_frame_7_buff[8];
UCHAR send_frame_8_buff[8];
UCHAR send_frame_9_buff[8];
UCHAR send_frame_10_buff[8];
// 受信バッファ
UCHAR recv_frame_1_buff[8];
UCHAR recv_frame_2_buff[8];
UCHAR recv_frame_3_buff[8];
UCHAR recv_frame_4_buff[8];
UCHAR recv_frame_5_buff[8];

// 送信フレーム情報
typedef struct {
	CAN_DRV_CH					ch;			// チャネル
	UINT						mbx_id;		// メールボックスID
	CAN_COMMON_FRAME_TYPE		frame_type;	// フレームタイプ
	UINT						can_id;		// CAN ID
	UINT						period;		// 周期
	UCHAR						size;		// サイズ
	UCHAR						*p_data;	// 送信バッファポインタ
} SEND_FRAME_INFO;
static const SEND_FRAME_INFO send_frame_info_tbl[CAN_MNG_SEND_FRAME_MAX] = {
//	ch				mbx_id					frame_type						can_id				
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x100,	100/CTRL_PERIOD,	8,	send_frame_1_buff},		// CAN_MNG_INFO_SEND_FRAME_1
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x101,	200/CTRL_PERIOD,	8,	send_frame_2_buff},		// CAN_MNG_INFO_SEND_FRAME_2
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x102,	300/CTRL_PERIOD,	8,	send_frame_3_buff},		// CAN_MNG_INFO_SEND_FRAME_3
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x103,	400/CTRL_PERIOD,	8,	send_frame_4_buff},		// CAN_MNG_INFO_SEND_FRAME_4
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x104,	500/CTRL_PERIOD,	8,	send_frame_5_buff},		// CAN_MNG_INFO_SEND_FRAME_5
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x105,	600/CTRL_PERIOD,	8,	send_frame_6_buff},		// CAN_MNG_INFO_SEND_FRAME_6
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x106,	700/CTRL_PERIOD,	8,	send_frame_7_buff},		// CAN_MNG_INFO_SEND_FRAME_7
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x107,	800/CTRL_PERIOD,	8,	send_frame_8_buff},		// CAN_MNG_INFO_SEND_FRAME_8
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x108,	900/CTRL_PERIOD,	8,	send_frame_9_buff},		// CAN_MNG_INFO_SEND_FRAME_9
	{CAN_DRV_CH_2,	CAN_COMMON_AUTO_MBX_ID,	CAN_COMMON_FRAME_TYPE_STANDARD,	SEND_CANID_0x109,	1000/CTRL_PERIOD,	8,	send_frame_10_buff},	// CAN_MNG_INFO_SEND_FRAME_10
};

// 受信フレーム情報
typedef struct {
	CAN_DRV_CH					ch;			// チャネル
	UINT						mbx_id;		// メールボックスID
	CAN_COMMON_FRAME_TYPE		frame_type;	// フレームタイプ
	UINT						can_id;		// CAN ID
	UCHAR						size;		// サイズ
	UCHAR						*p_data;	// 受信バッファポインタ
} RECV_FRAME_INFO;
static const RECV_FRAME_INFO recv_frame_info_tbl[CAN_MNG_RECV_FRAME_MAX] = {
//	ch				mbx_id						frame_type						can_id				
	{CAN_DRV_CH_2,	CAN_DRV_CH_2_RX_MAILBOX_0, CAN_COMMON_FRAME_TYPE_STANDARD,	RECV_CANID_0x300, 8, recv_frame_1_buff},		// CAN_MNG_RECV_FRAME_1
	{CAN_DRV_CH_2,	CAN_DRV_CH_2_RX_MAILBOX_0, CAN_COMMON_FRAME_TYPE_STANDARD,	RECV_CANID_0x400, 8, recv_frame_2_buff},		// CAN_MNG_RECV_FRAME_2
	{CAN_DRV_CH_2,	CAN_DRV_CH_2_RX_MAILBOX_1, CAN_COMMON_FRAME_TYPE_STANDARD,	RECV_CANID_0x500, 8, recv_frame_3_buff},		// CAN_MNG_RECV_FRAME_3
	{CAN_DRV_CH_2,	CAN_DRV_CH_2_RX_MAILBOX_1, CAN_COMMON_FRAME_TYPE_STANDARD,	RECV_CANID_0x600, 8, recv_frame_4_buff},		// CAN_MNG_RECV_FRAME_4
	{CAN_DRV_CH_2,	CAN_DRV_CH_2_RX_MAILBOX_1, CAN_COMMON_FRAME_TYPE_STANDARD,	RECV_CANID_0x700, 8, recv_frame_5_buff},		// CAN_MNG_RECV_FRAME_5
};

// メールボックス情報 受信 CH1
static const UINT filter0_ch1[] =
{
	FILTER_LAST,
};
static const UINT filter1_ch1[] =
{
	FILTER_LAST,
};

static const CAN_COMMON_RX_MAILBOX_INFO rx_mailbox_info_ch1[CAN_DRV_CH_1_RX_MAILBOX_MAX] =
{	//mbx_id						frame_type							mask			filter
	{CAN_DRV_CH_1_RX_MAILBOX_0,		CAN_COMMON_FRAME_TYPE_STANDARD,		0x00000000,		filter0_ch1},
	{CAN_DRV_CH_1_RX_MAILBOX_1,		CAN_COMMON_FRAME_TYPE_STANDARD,		0x00000000,		filter1_ch1},
};

// メールボックス情報 受信 CH2
static const UINT filter0_ch2[] =
{
	RECV_CANID_0x300,
	RECV_CANID_0x400,
	FILTER_LAST,
};
static const UINT filter1_ch2[] =
{
	RECV_CANID_0x500,
	RECV_CANID_0x600,
	RECV_CANID_0x700,
	FILTER_LAST,
};
static const CAN_COMMON_RX_MAILBOX_INFO rx_mailbox_info_ch2[CAN_DRV_CH_2_RX_MAILBOX_MAX] =
{	//mbx_id						frame_type							mask			filter
	{CAN_DRV_CH_2_RX_MAILBOX_0,		CAN_COMMON_FRAME_TYPE_STANDARD,		0x000007FF,		filter0_ch2},
	{CAN_DRV_CH_2_RX_MAILBOX_1,		CAN_COMMON_FRAME_TYPE_STANDARD,		0x000007FF,		filter1_ch2},
};

// スリープ情報
typedef struct {
	UCHAR is_sleep;
} SLEEP_INFO;
static const SLEEP_INFO sleep_ch_tbl[CAN_DRV_CH_MAX] = {
	{0},	// CAN_DRV_CH_1
	{1},	// CAN_DRV_CH_2
};

// メールボックステーブル
typedef struct {
	UCHAR								mbox_num;
	const CAN_COMMON_RX_MAILBOX_INFO	*p_mbox_info;
} CH_MBOX_INFO;
static const CH_MBOX_INFO ch_mbox_info[CAN_DRV_CH_MAX] = {
	{CAN_DRV_CH_1_RX_MAILBOX_MAX,	rx_mailbox_info_ch1},
	{CAN_DRV_CH_2_RX_MAILBOX_MAX,	rx_mailbox_info_ch2},
};

// 制御用ブロック
typedef struct {
	UINT					state;									// 状態
	UINT					ch_state[CAN_DRV_CH_MAX];				// チャネルの状態
	UCHAR					timer_id;								// タイマーID
	UINT					t[CAN_MNG_SEND_FRAME_MAX];				// タイマ
	CAN_MNG_RECV_CALLBACK	rcv_callback[CAN_MNG_RECV_FRAME_MAX];	// 受信コールバック
	UCHAR					flg_id[EVENT_TYPE_MAX];					// フラグID
} CAN_MNG_CTL;
static CAN_MNG_CTL can_mng_ctl;
#define get_myself() (&can_mng_ctl)

// コールバック
static void callback_timer(ULONG arg)
{
	CAN_MNG_CTL *this = get_myself();
	
	// イベントセット
	osal_event_flags_set(this->flg_id[EVENT_TYPE_LOCAL], PERIODIC_EVENT, TX_OR);
}

// メールボックス 受信処理
static UINT mbox_rx_proc(CAN_DRV_CH ch, UINT ret)
{
	CAN_MNG_CTL *this = &can_mng_ctl;
	const CH_MBOX_INFO *p_ch_info;
	const RECV_FRAME_INFO *p_frame_info;
	UCHAR mbox_idx;
	UINT can_id;
	UINT ercd;
	UCHAR data[8];
	UCHAR size;
	UCHAR i;
	
	p_ch_info = &ch_mbox_info[ch];
	// 受信したメールボックスからデータを取得
	for (mbox_idx = 0; mbox_idx < p_ch_info->mbox_num; mbox_idx++) {
		// 受信あり
		if ((ret & (1UL << mbox_idx)) != 0) {
			if ((ercd = can_drv_recv(ch, mbox_idx, &can_id, data, &size)) != TX_SUCCESS) {
				continue;
			}
			// コールバック処理
			for (i = 0; i < CAN_MNG_RECV_FRAME_MAX; i++) {
				// フレーム情報取得
				p_frame_info = &recv_frame_info_tbl[i];
				// コールバック呼び出し
				if ((can_id == p_frame_info->can_id) && (this->rcv_callback[i] != NULL)) {
					// コピー
					memcpy(p_frame_info->p_data, data, p_frame_info->size);
					// 呼び出し
					this->rcv_callback[i](p_frame_info->p_data, p_frame_info->size);
					break;
				}
			}
		}
	}
	
	return ercd;
}

// 受信処理
static void recv_func(void)
{
	UINT ercd;
	UINT ret = 0;
	CAN_DRV_CH ch;
	
	// 受信チェック
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// 受信チェック
		ercd = can_drv_rx_check(ch, &ret);
		if ((ercd != TX_SUCCESS) || (ret == 0)) {
			continue;
		}
		// メールボックス受信処理
		ercd = mbox_rx_proc(ch, ret);
		if (ercd != TX_SUCCESS) {
			continue;
		}
	}
}

// 送信処理
static void send_func(void)
{
	CAN_MNG_CTL *this = &can_mng_ctl;
	const SEND_FRAME_INFO *p_s_info;
	UCHAR send_frame[8];
	UINT ercd;
	UCHAR i;
	
	// 全送信フレームチェック
	for (i = 0; i < CAN_MNG_SEND_FRAME_MAX; i++) {
		// 送信情報取得
		p_s_info = &send_frame_info_tbl[i];
		// バスオフなら送信しない
		if ((this->ch_state[p_s_info->ch] & CH_ST_BUSOFF_BMP) != 0) {
			continue;
		}
		// 送信周期になった
		if (this->t[i]++ == p_s_info->period) {
			// いったん送信データを取得
			__disable_irq();
			memcpy(send_frame, p_s_info->p_data, sizeof(send_frame));
			__enable_irq();
			// 送信
			ercd = can_drv_send(p_s_info->ch, p_s_info->mbx_id, p_s_info->frame_type, p_s_info->can_id, send_frame, sizeof(send_frame));
			if (ercd != TX_SUCCESS) {
				console_printf("send failed\n");
			}
			// クリア
			this->t[i] = 0;
		}
	}
}

// 状態更新処理
static void sts_update(void)
{
	CAN_MNG_CTL *this = &can_mng_ctl;
	CAN_DRV_CH ch;
	UINT ercd;
	UINT sts = 0;
	
	// 全チャネルチェック
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// 状態取得
		ercd = can_drv_get_status(ch, &sts);
		if (ercd != TX_SUCCESS) {
			continue;
		}
		// とりあえずバスオフチェックのみチェック
		// バスオフ発生
		if (((sts & CAN_COMMON_STS_RXOVER) != 0) && ((this->ch_state[ch] & CH_ST_RXERR_BMP) == 0)) {
			console_printf("busoff occur\n");
			this->ch_state[ch] |= CH_ST_BUSOFF_BMP;
			
		// バスオフ復帰
		} else if (((sts & CAN_COMMON_STS_RXOVER) == 0) && ((this->ch_state[ch] & CH_ST_RXERR_BMP) != 0)) {
			console_printf("busoff recovery\n");
			this->ch_state[ch] &= ~CH_ST_BUSOFF_BMP;
			
		// その他
		} else {
			;
		}
	}
}

// 周期処理
static void periodic_func(void)
{
	CAN_MNG_CTL *this = get_myself();
	
	// アクティブでないならエラー返して終了
	if (this->state != ST_ACTIVE) {
		return;
	}
	
	// 状態更新処理
	sts_update();
	
#ifdef RX_PERIOD_CHECK
	// 周期受信処理
	recv_func();
#endif
	
	// 送信処理
	send_func();
}

// アクティブ
// [メモ]
// CH毎にopenするということはあまりないのでactiveとする
// activeでデバイス、ドライバをすべてopenする
// また、メールボックスの設定もする
static void active_func(void)
{
	CAN_MNG_CTL *this = get_myself();
	const CAN_COMMON_RX_MAILBOX_INFO *p_info;
	const CH_MBOX_INFO *p_ch_info;
	UINT ercd;
	CAN_DRV_CH ch;
	UINT i;
	
	// 初期化してなかったらエラー返して終了
	if (this->state != ST_INITIALIZED) {
		return;
	}
	
	// 全ch
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// オープン
		if ((ercd = can_drv_open(ch)) != TX_SUCCESS) {
			goto EXIT;
		}
		// 受信メールボックス設定
		p_ch_info = &ch_mbox_info[ch];
		for (i = 0; i < p_ch_info->mbox_num; i++) {
			// 受信メールボックス情報取得
			p_info = &(p_ch_info->p_mbox_info[i]);
			if ((ercd = can_drv_set_mailbox(ch, p_info)) != TX_SUCCESS) {
				goto EXIT;
			}
		}
		// 開始
		if ((ercd = can_drv_start(ch)) != TX_SUCCESS) {
			goto EXIT;
		}
	}
	
	// 状態更新
	this->state = ST_ACTIVE;
	
EXIT:
	return;
}

// インアクティブ
static void inactive_func(void)
{
	CAN_MNG_CTL *this = get_myself();
	UINT ercd;
	CAN_DRV_CH ch;
	
	// アクティブでないならエラー返して終了
	if (this->state != ST_ACTIVE) {
		return;
	}
	
	// 全ch
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// 開始
		if ((ercd = can_drv_stop(ch)) != TX_SUCCESS) {
			goto EXIT;
		}
	}
	
	// 状態更新
	this->state = ST_INITIALIZED;
	
EXIT:
	return;
}

// スリープ
static void sleep_func(void)
{
	CAN_MNG_CTL *this = get_myself();
	UINT ercd;
	CAN_DRV_CH ch;
	const SLEEP_INFO *p_info;
	
	// アクティブでないならエラー返して終了
	if (this->state != ST_ACTIVE) {
		osal_event_flags_set(this->flg_id[EVENT_TYPE_SLEEP], SLEEP_SET_NG, TX_OR);
		return;
	}
	
	// 全ch
	for (ch = 0; ch < CAN_DRV_CH_MAX; ch++) {
		// スリープ情報取得
		p_info = &sleep_ch_tbl[ch];
		// スリープ対象でなければ次へ
		if (p_info->is_sleep == 0) {
			continue;
		}
		// スリープ
		if ((ercd = can_drv_sleep(ch)) != TX_SUCCESS) {
			goto EXIT;
		}
	}
	
	// 状態更新
	this->state = ST_INITIALIZED;
	
	osal_event_flags_set(this->flg_id[EVENT_TYPE_SLEEP], SLEEP_SET_OK, TX_OR);
	return;
	
EXIT:
	osal_event_flags_set(this->flg_id[EVENT_TYPE_SLEEP], SLEEP_SET_NG, TX_OR);
	return;
}

// イベント処理
static const EVENT_FUNC event_func[] = {
	periodic_func,	// PERIODIC_EVENT
	recv_func,		// RECEIVED_EVENT
	active_func,	// ACTIVE_EVENT
	inactive_func,	// INACTIVE_EVENT
	sleep_func,		// SLEEP_EVENT
};

/* USER CODE BEGIN Header_StartCanTask */
/**
* @brief Function implementing the CanTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCanTask */
static void CanMngTask(ULONG arg)
{
	CAN_MNG_CTL *this = get_myself();
	EVENT_FUNC evt_func;
	UCHAR evt_idx;
	UINT ercd;
	ULONG evt;
	
	/* USER CODE BEGIN StartCanTask */
	/* Infinite loop */
	for(;;) {
		// イベント待機
		if ((ercd = osal_event_flags_get(this->flg_id[EVENT_TYPE_LOCAL], ALL_EVENT, TX_OR_CLEAR, &evt,  TX_WAIT_FOREVER)) != TX_SUCCESS) {
			continue;
		}
		// イベント関数テーブルのインデックスに変換
		for (evt_idx = 0; evt_idx < 32; evt_idx++) {
			if ((evt & (1UL << evt_idx)) != 0) {
				// イベント処理実行
				evt_func = event_func[evt_idx];
				evt_func();
			}
		}
	}
	/* USER CODE END StartCanTask */
}

// 初期化
void can_mng_init(void)
{
	CAN_MNG_CTL *this = get_myself();
	UINT ercd;
	
	// コンテキスト初期化
	memset(this, 0, sizeof(CAN_MNG_CTL));
	
	// タイマ作成
	if ((ercd = osal_timer_create(&(this->timer_id), "CanMngTimer", callback_timer, 0, CTRL_PERIOD, CTRL_PERIOD)) != TX_SUCCESS) {
		;
	}
	
	// イベント作成
	if ((ercd = osal_event_flags_create(&(this->flg_id[EVENT_TYPE_LOCAL]), "CanMngLocal")) != TX_SUCCESS) {
		;
	}
	if ((ercd = osal_event_flags_create(&(this->flg_id[EVENT_TYPE_SLEEP]), "CanMngSleep")) != TX_SUCCESS) {
		;
	}
	
	// タスク生成
	if ((ercd = osal_thread_create("CanMng", CanMngTask, 0, 512, 10)) != TX_SUCCESS) {
		;
	}
	
	// 状態更新
	this->state = ST_INITIALIZED;
	
}

// アクティブ
// [メモ]
// CH毎にopenするということはあまりないのでactiveとする
// activeでデバイス、ドライバをすべてopenする
// また、メールボックスの設定もする
UINT can_mng_active(void)
{
	CAN_MNG_CTL *this = get_myself();
	
	// イベントセット
	return osal_event_flags_set(this->flg_id[EVENT_TYPE_LOCAL], ACTIVE_EVENT, TX_OR);
}

// インアクティブ
UINT can_mng_inactive(void)
{
	CAN_MNG_CTL *this = get_myself();
	
	// イベントセット
	return osal_event_flags_set(this->flg_id[EVENT_TYPE_LOCAL], INACTIVE_EVENT, TX_OR);
}

// スリープ
// 一つしかスリープ要求タスクIDを覚えられないため、複数個所から呼ばないこと
UINT can_mng_sleep(void)
{
	CAN_MNG_CTL *this = get_myself();
	UINT ercd;
	ULONG evt;
	
	// イベントセット
	if ((ercd = osal_event_flags_set(this->flg_id[EVENT_TYPE_LOCAL], SLEEP_EVENT, TX_OR)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// スリープ設定待ち
	if ((ercd = osal_event_flags_get(this->flg_id[EVENT_TYPE_SLEEP], (SLEEP_SET_OK|SLEEP_SET_NG), TX_OR_CLEAR, &evt, 5000)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// Sleep処理失敗
	if ((evt & SLEEP_SET_NG) != 0) {
		ercd = TX_NOT_DONE;
	}
	
EXIT:
	return ercd;
}

// 受信フレームのデータを取得
// 割込み禁止して呼ぶこと
UCHAR *can_mng_get_recv_data(UINT frame_type)
{
	const RECV_FRAME_INFO *p_info;
	
	// パラメータチェック
	if (frame_type >= CAN_MNG_RECV_FRAME_MAX) {
		return NULL;
	}
	
	// 受信フレーム取得
	p_info = &recv_frame_info_tbl[frame_type];
	
	return p_info->p_data;
}

// 送信フレームのデータを取得
// 割込み禁止して呼ぶこと
UCHAR *can_mng_get_send_data(UINT frame_type)
{
	const SEND_FRAME_INFO *p_info;
	
	// パラメータチェック
	if (frame_type >= CAN_MNG_SEND_FRAME_MAX) {
		return NULL;
	}
	
	// 受信フレーム取得
	p_info = &send_frame_info_tbl[frame_type];
	
	return p_info->p_data;
}

// 受信コールバック関数登録
UINT can_mng_reg_recv_callback(UINT frame_type, CAN_MNG_RECV_CALLBACK callback)
{
	CAN_MNG_CTL *this = &can_mng_ctl;

	// パラメータチェック
	if ((frame_type >= CAN_MNG_RECV_FRAME_MAX) ||
		(callback == NULL)) {
		return TX_OPTION_ERROR;
	}

	// コールバック登録
	this->rcv_callback[frame_type] = callback;

	return TX_SUCCESS;
}