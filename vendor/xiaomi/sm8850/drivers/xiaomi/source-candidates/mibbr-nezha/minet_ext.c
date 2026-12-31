// SPDX-License-Identifier: (BSD-2-Clause OR GPL-2.0)
/* Nezha MIBBR output hooks, derived from the public Dada reconstruction. */
#include <linux/init.h>
#include <linux/ip.h>
#include <linux/ipv6.h>
#include <linux/module.h>
#include <linux/netfilter.h>
#include <net/net_namespace.h>
#include <net/tcp.h>

#include "mibbr_internal.h"

static void mibbr_check_socket(struct sock *sk, struct sk_buff *skb)
{
	struct inet_connection_sock *icsk;
	struct tcp_sock *tp;
	int ret;

	if (!sk || !sk_fullsock(sk) || sk->sk_protocol != IPPROTO_TCP ||
	    (sk->sk_state != TCP_ESTABLISHED && sk->sk_state != TCP_SYN_SENT))
		return;
	icsk = inet_csk(sk);
	tp = tcp_sk(sk);
	if (skb && is_trace_id(sk->sk_uid.val)) {
		const struct tcphdr *th = tcp_hdr(skb);

		pr_info("bbr_tx:sk=%p,appl=%u,ca_state=%u,sp=%u,dp=%u,seq=%u,aseq=%u,len=%u,una=%u,nxt=%u,wseq=%u,cwnd=%u,inflight=%u,srtt=%u,pacing=%lu,wmalloc=%u\n",
			sk, tp->rate_app_limited, icsk->icsk_ca_state,
			ntohs(th->source), ntohs(th->dest), ntohl(th->seq), ntohl(th->ack_seq),
			skb->len, tp->snd_una, tp->snd_nxt, tp->write_seq, tcp_snd_cwnd(tp),
			tcp_packets_in_flight(tp), tp->srtt_us >> 3, sk->sk_pacing_rate,
			refcount_read(&sk->sk_wmem_alloc));
	}
	if (!is_mibbr_white_app(sk->sk_uid.val) ||
	    (icsk->icsk_ca_ops && !strcmp(icsk->icsk_ca_ops->name, "mibbr")))
		return;
	ret = xm_set_mibbr(sk);
	if (ret)
		pr_warn("mibbr: congestion-control switch failed for UID %u: %d\n",
			sk->sk_uid.val, ret);
}

static unsigned int mibbr_output4(void *private, struct sk_buff *skb,
				 const struct nf_hook_state *state)
{
	if (ip_hdr(skb)->protocol == IPPROTO_TCP)
		mibbr_check_socket(skb->sk, skb);
	return NF_ACCEPT;
}

static unsigned int mibbr_output6(void *private, struct sk_buff *skb,
				 const struct nf_hook_state *state)
{
	if (ipv6_hdr(skb)->nexthdr == IPPROTO_TCP)
		mibbr_check_socket(skb->sk, NULL);
	return NF_ACCEPT;
}

static const struct nf_hook_ops mibbr_hooks[] = {
	{
		.hook = mibbr_output4,
		.pf = NFPROTO_IPV4,
		.hooknum = NF_INET_LOCAL_OUT,
		.priority = 1,
	}, {
		.hook = mibbr_output6,
		.pf = NFPROTO_IPV6,
		.hooknum = NF_INET_LOCAL_OUT,
		.priority = 1,
	}
};

static int __init mibbr_module_init(void)
{
	int ret = mibbr_register();

	if (ret)
		return ret;
	ret = bbr_config_init();
	if (ret)
		goto unregister_ca;
	ret = nf_register_net_hooks(&init_net, mibbr_hooks, ARRAY_SIZE(mibbr_hooks));
	if (!ret)
		return 0;
	mibbr_config_exit();
unregister_ca:
	mibbr_unregister();
	return ret;
}

static void __exit mibbr_module_exit(void)
{
	nf_unregister_net_hooks(&init_net, mibbr_hooks, ARRAY_SIZE(mibbr_hooks));
	mibbr_config_exit();
	mibbr_unregister();
}

module_init(mibbr_module_init);
module_exit(mibbr_module_exit);
MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("Xiaomi kernel network extension");
