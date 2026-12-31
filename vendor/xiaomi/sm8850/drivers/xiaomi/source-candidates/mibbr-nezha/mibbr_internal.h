/* SPDX-License-Identifier: (BSD-2-Clause OR GPL-2.0) */
#ifndef _NEZHA_MIBBR_INTERNAL_H
#define _NEZHA_MIBBR_INTERNAL_H

#include <linux/types.h>

struct sock;

int xm_set_mibbr(struct sock *sk);
int is_trace_id(int uid);
bool is_mibbr_white_app(int uid);
int mibbr_register(void);
void mibbr_unregister(void);
int bbr_config_init(void);
void mibbr_config_exit(void);

#endif
