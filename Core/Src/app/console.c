/*
 * console.c
 *
 *  Created on: 2024/10/09
 *      Author: mito
 */
#include <stdarg.h>
#include <string.h>
#include "app_threadx.h"
#include "osal.h"
#include "console.h"
#include "usart_drv.h"

#define CONOLE_BUF_SIZE			(64)		// コマンドラインバッファサイズ
#define STACK_SIZE				(512)		// スタックサイズ
#define CONOLE_CMD_NUM			(16)		// 設定できるコマンドの数
#define CONSOLE_ARG_MAX			(10)		// 引数の個数の最大値
#define CONSOLE_SEND_MAX		(128)		// コンソール出力する最大の文字数
#define CONSOLE_SEND_QUEUE_NUM	(32)		// コンソール送信用のキューサイズ (*)128byteのメッセージが32段ある

// 制御ブロック
typedef struct {
	char			buf[CONOLE_BUF_SIZE];		// コマンドラインバッファ
	UCHAR			buf_idx;					// コマンドラインバッファインデックス
	COMMAND_INFO	cmd_info[CONOLE_CMD_NUM];	// コマンド関数
	UCHAR			cmd_idx;					// コマンド関数インデックス
	UCHAR			queue_id;					// キューID
} CONSOLE_CB;
static CONSOLE_CB console_cb;
#define get_myself() (&console_cb)

// 特定の文字位置を取得
UCHAR find_str(char str, char *data)
{
	char *start_addr, *end_addr;
	UCHAR pos = 0;
	
	// 開始アドレスを取得
	start_addr = data;
	
	// 特定の文字の位置を取得
	end_addr = strchr(data, str);
	
	if (end_addr != NULL) {
		pos = (UCHAR)(end_addr - start_addr);
	}
	
	return pos;
}

/**
**---------------------------------------------------------------------------
**  Abstract: Convert integer to ascii
**  Returns:  void
**---------------------------------------------------------------------------
*/
void ts_itoa(char **buf, unsigned int d, int base)
{
	int div = 1;
	while (d/div >= base)
		div *= base;

	while (div != 0)
	{
		int num = d/div;
		d = d%div;
		div /= base;
		if (num > 9)
			*((*buf)++) = (num-10) + 'A';
		else
			*((*buf)++) = num + '0';
	}
}

/**
**---------------------------------------------------------------------------
**  Abstract: Calculate maximum length of the resulting string from the
**            format string and va_list va
**  Returns:  Maximum length
**---------------------------------------------------------------------------
*/
static int ts_formatlength(const char *fmt, va_list va)
{
	int length = 0;
	while (*fmt)
	{
		if (*fmt == '%')
		{
			++fmt;
			switch (*fmt)
			{
			  case 'c':
		  		  va_arg(va, int);
				  ++length;
				  break;
			  case 'd':
			  case 'i':
			  case 'u':
				  /* 32 bits integer is max 11 characters with minus sign */
				  length += 11;
				  va_arg(va, int);
				  break;
			  case 's':
			  	  {
			  		  char * str = va_arg(va, char *);
			  		  while (*str++)
			  			  ++length;
			  	  }
				  break;
			  case 'x':
			  case 'X':
				  /* 32 bits integer as hex is max 8 characters */
				  length += 8;
				  va_arg(va, unsigned int);
				  break;
			  default:
				  ++length;
				  break;
			}
		}
		else
		{
			++length;
		}
		++fmt;
	}
	return length;
}

/**
**---------------------------------------------------------------------------
**  Abstract: Writes arguments va to buffer buf according to format fmt
**  Returns:  Length of string
**---------------------------------------------------------------------------
*/
int ts_formatstring(char *buf, const char *fmt, va_list va)
{
	char *start_buf = buf;
	while(*fmt)
	{
		/* Character needs formating? */
		if (*fmt == '%')
		{
			switch (*(++fmt))
			{
			  case 'c':
				*buf++ = va_arg(va, int);
				break;
			  case 'd':
			  case 'i':
				{
					signed int val = va_arg(va, signed int);
					if (val < 0)
					{
						val *= -1;
						*buf++ = '-';
					}
					ts_itoa(&buf, val, 10);
				}
				break;
			  case 's':
				{
					char * arg = va_arg(va, char *);
					while (*arg)
					{
						*buf++ = *arg++;
					}
				}
				break;
			  case 'u':
					ts_itoa(&buf, va_arg(va, unsigned int), 10);
				break;
			  case 'x':
			  case 'X':
					ts_itoa(&buf, va_arg(va, int), 16);
				break;
			  case '%':
				  *buf++ = '%';
				  break;
			}
			fmt++;
		}
		/* Else just copy */
		else
		{
			*buf++ = *fmt++;
		}
	}
	*buf = 0;

	return (int)(buf - start_buf);
}

// コンソールからの入力を受信する関数
static UCHAR console_recv(void)
{
	UCHAR data;
	INT size;
	
	while(1) {
		// 受信できるで待つ
		size = usart_drv_recv(USART_DRV_DEV_CONSOLE, &data, 1, 1000);
		// 期待したサイズ読めた？
		if (size == 1) {
			break;
		}
	}
	
	return data;
}

// コンソールからの入力を受信する関数
static void console_analysis(UCHAR data)
{
	CONSOLE_CB *this = get_myself();
	COMMAND_INFO *cmd_info;
	UCHAR i, j;
	UCHAR argc = 0;
	char *argv[CONSOLE_ARG_MAX];
	UCHAR base_pos = 0;
	UCHAR sp_pos = 0;
	
	switch (data) {
		case '\t':	// tab
			// コマンドの一覧を表示
			console_printf("\n");
			for (i = 0; i < this->cmd_idx; i++) {
				cmd_info = &(this->cmd_info[i]);
				console_printf(cmd_info->input);
				console_printf("\n");
			}
			console_printf("\n");
			break;
		case '\b':	// back space
			break;
		case '\n':	// Enter
			// NULL文字を設定
			this->buf[this->buf_idx++] = '\0';
			// コマンドに設定されている？
			for (i = 0; i < this->cmd_idx; i++) {
				cmd_info = &(this->cmd_info[i]);
				// コマンド名が一致した
				if (memcmp(this->buf, cmd_info->input, strlen(cmd_info->input)) == 0) {
					// 引数解析 (*) 先頭に空白は絶対に入れないこと！！
					for (j = 0; j < CONSOLE_ARG_MAX; j++) {
						// 空白を検索
						sp_pos = find_str(' ', &(this->buf[base_pos]));
						// 引数設定
						argv[argc++] = &(this->buf[base_pos]);
						// 空白がなかった
						if (sp_pos == 0) {
							break;
						}
						// 空白をNULL文字に設定
						this->buf[base_pos+sp_pos] = '\0';
						// 検索開始位置を更新 
						base_pos += sp_pos + 1;
					}
					// コマンド実行
					cmd_info->func(argc, argv);
					break;
				}
			}
			// その他あればここで処理する
			// コマンドラインバッファインデックスをクリア
			this->buf_idx = 0;
			break;
		default:
			// データをバッファを格納
			this->buf[this->buf_idx++] = data;
			break;
	}
	
	return;
}

// コンソール送信タスク
void StartConsoleSend(ULONG arg)
{
	CONSOLE_CB *this =  get_myself();
	UINT ret;
	INT ercd;
	char print_buf[CONSOLE_SEND_MAX];
	UINT size;
	
	while (1) {
		// 送信データ待ち
		ret = osal_queue_receive(this->queue_id, print_buf, TX_WAIT_FOREVER);
		if (ret != TX_SUCCESS) {
			continue;
		}
		// サイズ取得
		size = strlen(print_buf);
		// コンソール出力
		ercd = usart_drv_send(USART_DRV_DEV_CONSOLE, (UCHAR*)print_buf, size, 10);
		if (ercd < 0) {
			// エラー処理
		}
	}
}

// コンソール受信タスク
void StartConsoleRecv(ULONG arg)
{
	CONSOLE_CB *this =  get_myself();
	UCHAR data[2];
	
	while (1) {
		// "command>"を出力
		if (this->buf_idx == 0) {
			console_printf("command>");
		}
		// コンソールからの入力を受信する
		data[0] = console_recv();
		data[1] = '\0';
		// 改行コード変換(\r→\n)
		if (data[0] == '\r') data[0] = '\n';
		// エコーバック
		console_printf("%c", data[0]);
		// 受信データ解析
		console_analysis(data[0]);
	}
}

// 初期化
UINT console_init(void)
{
	CONSOLE_CB *this =  get_myself();
	UINT ercd;
	
	// 初期化
	memset(this, 0x00, sizeof(CONSOLE_CB));
	
	// オープン
	if ((ercd = usart_drv_open(USART_DRV_DEV_CONSOLE)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// メールキュー作成
	if ((ercd = osal_queue_create(&(this->queue_id), "ConsoleQueue", CONSOLE_SEND_MAX, CONSOLE_SEND_QUEUE_NUM)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// 送信タスク作成
	if ((ercd = osal_thread_create("ConsoleSend", StartConsoleSend, 0, STACK_SIZE, 10)) != TX_SUCCESS) {
		goto EXIT;
	}
	
	// 受信タスク作成
	if ((ercd = osal_thread_create("ConsoleRecv", StartConsoleRecv, 0, STACK_SIZE, 10)) != TX_SUCCESS) {
		goto EXIT;
	}
	
EXIT:
	return ercd;
}

void console_printf(const char *fmt, ...)
{
	CONSOLE_CB *this = get_myself();
	INT length = 0;
	va_list va;
	char output[CONSOLE_SEND_MAX];
	
	va_start(va, fmt);
	length = ts_formatlength(fmt, va);
	va_end(va);
	
	// 最大数を超えている場合は終了
	if (length > CONSOLE_SEND_MAX) {
		return;
	}
	
	// 初期化
	memset(output, 0x00, CONSOLE_SEND_MAX);
	
	va_start(va, fmt);
	length = ts_formatstring(output, fmt, va);
	// コンソール送信タスクへ送信
	osal_queue_send(this->queue_id, output, TX_NO_WAIT);
	va_end(va);
	
}

// コマンドを設定する関数
UINT console_set_command(COMMAND_INFO *cmd_info)
{
	CONSOLE_CB *this;
	
	// コマンド関数がNULLの場合エラーを返して終了
	if (cmd_info == NULL) {
		return TX_PTR_ERROR;
	}
	
	// 制御ブロックの取得
	this = get_myself();
	
	// もうコマンド関数を登録できない場合はエラーを返して終了
	if (this->cmd_idx >= CONOLE_CMD_NUM) {
		return TX_NO_MEMORY;
	}
	
	// 登録
	this->cmd_info[this->cmd_idx].input = cmd_info->input;
	this->cmd_info[this->cmd_idx].func = cmd_info->func;
	this->cmd_idx++;
	
	return TX_SUCCESS;
}

