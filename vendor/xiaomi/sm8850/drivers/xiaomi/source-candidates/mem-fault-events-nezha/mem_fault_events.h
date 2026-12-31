/* SPDX-License-Identifier: GPL-2.0 */
#ifndef NEZHA_MEM_FAULT_EVENTS_H
#define NEZHA_MEM_FAULT_EVENTS_H

/* A successful call transfers data to exactly one callback. IRQ/NMI callers
 * are rejected. The callback receives the userspace result, -1 when busy,
 * -2 on timeout, or -4 during coordinator removal.
 */
int dump_trace_and_send_event(int event_code, int timeout_second,
		void *private_data, void (*callback)(void *private_data, int error_code));

#endif
