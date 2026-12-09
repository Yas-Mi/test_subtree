/*
 * osal.h
 *
 *  Created on: Aug 20, 2025
 *      Author: User
 */

#ifndef SRC_OSAL_H_
#define SRC_OSAL_H_

extern void osal_init(void);
extern UINT osal_thread_create(char *name_ptr, VOID (*entry_function)(ULONG), ULONG entry_input, ULONG stack_size, UINT priority);
extern UINT osal_queue_create(UCHAR *p_queue_id, CHAR *name_ptr, UINT message_size, ULONG queue_size);
extern UINT osal_event_flags_create(UCHAR *p_flg_id, char *name_ptr);
extern UINT osal_event_flags_set(UCHAR flg_id, ULONG flags_to_set, UINT set_option);
extern UINT osal_event_flags_get(UCHAR flg_id, ULONG requested_flags, UINT get_option, ULONG *actual_flags_ptr, ULONG wait_option);
extern UINT osal_timer_create(UCHAR *p_timer_id, char *name_ptr, VOID (*expiration_function)(ULONG), ULONG expiration_input, ULONG initial_ticks, ULONG reschedule_ticks);
extern UINT osal_thread_sleep(ULONG timer_ticks);
extern UINT osal_queue_send(UCHAR queue_id, VOID *source_ptr, ULONG wait_option);
extern UINT osal_queue_receive(UCHAR queue_id, VOID *destination_ptr, ULONG wait_option);

#endif /* SRC_OSAL_H_ */
