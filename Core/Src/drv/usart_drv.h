/*
 * usart_drv.h
 *
 *  Created on: 2024/10/14
 *      Author: user
 */

#ifndef DRV_USART_DRV_H_
#define DRV_USART_DRV_H_

typedef enum {
	USART_DRV_DEV_CONSOLE = 0,
	USART_DRV_DEV_MAX,
} USART_DRV_DEV;

extern UINT usart_drv_init(void);
extern UINT usart_drv_open(USART_DRV_DEV dev);
extern INT usart_drv_send(USART_DRV_DEV dev, UCHAR *p_data, UINT size, INT tmout);
extern INT usart_drv_recv(USART_DRV_DEV dev, UCHAR *p_data, UINT size, INT tmout);


#endif /* DRV_USART_DRV_H_ */
