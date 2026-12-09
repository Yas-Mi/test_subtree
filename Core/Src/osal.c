/*
 * os_wrap.c
 *
 *  Created on: Jun 17, 2025
 *      Author: User
 */
#include <string.h>
#include "app_threadx.h"
#include "console.h"

#define ALL_STACK_SIZE		(32*1024)
#define ALL_QUEUE_SIZE		(2*1024)
#define THREAD_NUM			(10)
#define FLAG_NUM			(10)
#define TIMER_NUM			(10)
#define QUEUE_NUM			(10)
#define NAME_SIZE			(32)

// タスク情報
typedef struct {
	TX_THREAD	thread;				// タスク
	UINT		stack_top;			// スタック先頭アドレス
	UINT		stack_size;			// スタックサイズ
	UINT		priority;			// 優先度
	CHAR		name[NAME_SIZE];	// 名前
} THREAD_INFO;

// フラグ情報
typedef struct {
	TX_EVENT_FLAGS_GROUP	group;				// フラグ
	CHAR					name[NAME_SIZE];	// 名前
} FLAG_INFO;

// タイマー情報
typedef struct {
	TX_TIMER	timer;				// タイマー
	CHAR		name[NAME_SIZE];	// 名前
} TIMER_INFO;

// キュー情報
typedef struct {
	TX_QUEUE	queue;				// キュー
	CHAR		name[NAME_SIZE];	// 名前
} QUEUE_INFO;

// コントロールブロック
typedef struct {
	TX_BYTE_POOL	byte_pool;
	TX_QUEUE		queue;
	THREAD_INFO		tsk_info[THREAD_NUM];
	UCHAR			tsk_use_num;
	FLAG_INFO		flg_info[FLAG_NUM];
	UCHAR			flg_use_num;
	TIMER_INFO		timer_info[TIMER_NUM];
	UCHAR			timer_use_num;
	QUEUE_INFO		queue_info[QUEUE_NUM];
	UCHAR			queue_use_num;
	UCHAR			pool[ALL_STACK_SIZE+ALL_QUEUE_SIZE];
} OSAL_CTL;
static OSAL_CTL osal_ctl;
#define get_myself()	&osal_ctl

void osal_init(void)
{
	OSAL_CTL *this = get_myself();
	UINT ercd;
	
	// 制御ブロック初期化
	memset(this, 0, sizeof(OSAL_CTL));
	
	// プール領域初期化
	memset(this->pool, 0xAA, sizeof(ALL_STACK_SIZE));
	
	// バイトプール生成
	if ((ercd = tx_byte_pool_create(&(this->byte_pool), "pool", this->pool, (ALL_STACK_SIZE+ALL_QUEUE_SIZE))) != TX_SUCCESS) {
		;
	}
	
}

// タスク作成
UINT osal_thread_create(char *name_ptr, VOID (*entry_function)(ULONG), ULONG entry_input, ULONG stack_size, UINT priority)
{
	OSAL_CTL *this = get_myself();
	UCHAR *pointer = NULL;
	UINT ercd;
	
	// まだタスク生成できるかチェック
	if (this->tsk_use_num >=THREAD_NUM) {
		return TX_NO_MEMORY;
	}
	
	// スタック領域確保
	if ((ercd = tx_byte_allocate(&(this->byte_pool), (VOID **)&pointer, stack_size, TX_NO_WAIT)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// タスク作成
	if ((ercd = tx_thread_create(&(this->tsk_info[this->tsk_use_num].thread), name_ptr, entry_function, entry_input, pointer, stack_size, priority, priority, TX_NO_TIME_SLICE, TX_AUTO_START)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// タスク情報を記憶
	this->tsk_info[this->tsk_use_num].stack_top = (UINT)pointer;
	this->tsk_info[this->tsk_use_num].stack_size = stack_size;
	this->tsk_info[this->tsk_use_num].priority = priority;
	memcpy(this->tsk_info[this->tsk_use_num].name, name_ptr, NAME_SIZE);
	
	// タスク生成数を増やす
	this->tsk_use_num++;
	
EXIT:
	// エラーだったらメモリ解放
	if ((ercd != TX_SUCCESS) && (pointer != NULL)) {
		tx_byte_release(pointer);
	}
	
	return ercd;
}

// キュー作成
// message_size : 1メッセージのサイズ[byte]
// queue_size   : メッセージ数
UINT osal_queue_create(UCHAR *p_queue_id, CHAR *name_ptr, UINT message_size, ULONG queue_size)
{
	OSAL_CTL *this = get_myself();
	UCHAR *pointer = NULL;
	UINT ercd;
	
	// パラメータチェック
	if (p_queue_id == NULL) {
		return TX_PTR_ERROR;
	}
	
	// まだイベント生成できるかチェック
	if (this->queue_use_num >= QUEUE_NUM) {
		return TX_NO_MEMORY;
	}
	
	// スタック領域確保
	if ((ercd = tx_byte_allocate(&(this->byte_pool), (VOID **)&pointer, (message_size * queue_size), TX_NO_WAIT)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// キュー作成
	if ((ercd = tx_queue_create(&(this->queue_info[this->queue_use_num].queue), name_ptr, message_size, pointer, queue_size)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// 取得したフラグIDを返す
	*p_queue_id = this->queue_use_num;
	
	// 使用キュー数を増やす
	this->queue_use_num++;
	
EXIT:
	// エラーだったらメモリ解放
	if ((ercd != TX_SUCCESS) && (pointer != NULL)) {
		tx_byte_release(pointer);
	}
	
	return ercd;
}

// メッセージ送信
UINT osal_queue_send(UCHAR queue_id, VOID *source_ptr, ULONG wait_option)
{
	OSAL_CTL *this = get_myself();
	QUEUE_INFO *p_info;
	UINT ercd;
	
	// パラメータチェック
	if (queue_id >= QUEUE_NUM) {
		return TX_SIZE_ERROR;
	}
	
	// キュー情報取得
	p_info = &(this->queue_info[queue_id]);
	
	// キュー送信
	if ((ercd = tx_queue_send(&(p_info->queue), source_ptr, wait_option)) != TX_SUCCESS) {
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// メッセージ受信
UINT osal_queue_receive(UCHAR queue_id, VOID *destination_ptr, ULONG wait_option)
{
	OSAL_CTL *this = get_myself();
	QUEUE_INFO *p_info;
	UINT ercd;
	
	// パラメータチェック
	if (queue_id >= QUEUE_NUM) {
		return TX_SIZE_ERROR;
	}
	
	// キュー情報取得
	p_info = &(this->queue_info[queue_id]);
	
	// キュー送信
	if ((ercd = tx_queue_receive(&(p_info->queue), destination_ptr, wait_option)) != TX_SUCCESS) {
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// イベント作成
UINT osal_event_flags_create(UCHAR *p_flg_id, char *name_ptr)
{
	OSAL_CTL *this = get_myself();
	UINT ercd;
	
	// パラメータチェック
	if (p_flg_id == NULL) {
		return TX_PTR_ERROR;
	}
	
	// まだイベント生成できるかチェック
	if (this->flg_use_num >= FLAG_NUM) {
		return TX_NO_MEMORY;
	}
	
	// フラグ作成
	if ((ercd = tx_event_flags_create(&(this->flg_info[this->flg_use_num].group), name_ptr)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// フラグ情報をコピー
	memcpy(this->flg_info[this->flg_use_num].name, name_ptr, NAME_SIZE);
	
	// 取得したフラグIDを返す
	*p_flg_id = this->flg_use_num;
	
	// 使用フラグ数を増やす
	this->flg_use_num++;
	
EXIT:
	return ercd;
}

// イベント送信
UINT osal_event_flags_set(UCHAR flg_id, ULONG flags_to_set, UINT set_option)
{
	OSAL_CTL *this = get_myself();
	UINT ercd;
	FLAG_INFO *p_info;
	
	if (flg_id >= FLAG_NUM) {
		return TX_SIZE_ERROR;
	}
	
	// フラグ情報取得
	p_info = &(this->flg_info[flg_id]);
	
	if ((ercd = tx_event_flags_set(&(p_info->group), flags_to_set, set_option)) != TX_SUCCESS) {
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// イベント受信
UINT osal_event_flags_get(UCHAR flg_id, ULONG requested_flags, UINT get_option, ULONG *actual_flags_ptr, ULONG wait_option)
{
	OSAL_CTL *this = get_myself();
	FLAG_INFO *p_info;
	UINT ercd;
	
	if (flg_id >= FLAG_NUM) {
		return TX_SIZE_ERROR;
	}
	
	// フラグ情報取得
	p_info = &(this->flg_info[flg_id]);
	
	if ((ercd = tx_event_flags_get(&(p_info->group), requested_flags, get_option, actual_flags_ptr, wait_option)) != TX_SUCCESS) {
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

// タイマー作成
UINT osal_timer_create(UCHAR *p_timer_id, char *name_ptr, VOID (*expiration_function)(ULONG), ULONG expiration_input, ULONG initial_ticks, ULONG reschedule_ticks)
{
	OSAL_CTL *this = get_myself();
	UINT ercd;
	
	// パラメータチェック
	if (p_timer_id == NULL) {
		return TX_PTR_ERROR;
	}
	
	// まだタイマー生成できるかチェック
	if (this->timer_use_num >= TIMER_NUM) {
		return TX_NO_MEMORY;
	}
	
	// タイマー作成
	if ((ercd = tx_timer_create(&(this->timer_info[this->timer_use_num].timer), name_ptr, expiration_function, expiration_input, initial_ticks, reschedule_ticks, TX_AUTO_ACTIVATE)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// 取得したタイマーIDを返す
	*p_timer_id = this->timer_use_num;
	
	// 使用タイマー数を増やす
	this->timer_use_num++;
	
EXIT:
	return ercd;
}

// スリープ
UINT osal_thread_sleep(ULONG timer_ticks)
{
	return tx_thread_sleep(timer_ticks);
}

// コマンド
static void osal_cmd_print_tsk(int argc, char *argv[])
{
	OSAL_CTL *this = get_myself();
	THREAD_INFO *p_info;
	UCHAR i;
	
	// タスク情報表示
	for (i = 0; i < this->tsk_use_num; i++) {
		p_info = &(this->tsk_info[i]);
		console_printf("====%d====\n");
		console_printf("%s\n", p_info->name);
		console_printf("stack_top  :0x%x\n", p_info->stack_top);
		console_printf("stack_size :%d\n", p_info->stack_size);
	}
}

// コマンド設定関数
void osal_set_cmd(void)
{
	COMMAND_INFO cmd;
	
	// コマンドの設定
	cmd.input = "print tsk";
	cmd.func = osal_cmd_print_tsk;
	console_set_command(&cmd);
}
