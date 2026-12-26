/* API compatibility layer: linux-4.2 driver on kernel 3.10.65 (THE A1200 / Pandory1200). */
#ifndef MT7601U_COMPAT310_H
#define MT7601U_COMPAT310_H

#include <linux/netdevice.h>
#include <linux/gfp.h>
#include <linux/usb.h>
#include <linux/skbuff.h>
#include <net/mac80211.h>

/* 3.10 has no ether_addr_copy() */
#ifndef ether_addr_copy
#define ether_addr_copy(dst, src)	memcpy((dst), (src), ETH_ALEN)
#endif

/* 3.10 has no STBC flag; bit 12 is free in ieee80211_rx_status.flag */
#ifndef RX_FLAG_STBC_SHIFT
#define RX_FLAG_STBC_SHIFT	12
#endif

/*
 * 3.10 has no ieee80211_tx_status_noskb(). Rate control only learns about
 * transmissions from ieee80211_tx_status*(), which looks the station up by
 * the addresses in the frame, so report the status on a header-only data
 * frame. It is not a QoS frame, so it never starts a BA session.
 */
#ifndef ieee80211_tx_status_noskb
static inline void ieee80211_tx_status_noskb(struct ieee80211_hw *hw,
		struct ieee80211_sta *sta, struct ieee80211_tx_info *info)
{
	struct ieee80211_hdr_3addr *hdr;
	struct sk_buff *skb;

	if (!sta)
		return;

	skb = alloc_skb(64 + sizeof(*hdr), GFP_ATOMIC);
	if (!skb)
		return;

	skb_reserve(skb, 64);
	hdr = (struct ieee80211_hdr_3addr *)skb_put(skb, sizeof(*hdr));
	memset(hdr, 0, sizeof(*hdr));
	hdr->frame_control = cpu_to_le16(IEEE80211_FTYPE_DATA |
					 IEEE80211_STYPE_DATA |
					 IEEE80211_FCTL_TODS);
	memcpy(hdr->addr1, sta->addr, ETH_ALEN);
	memcpy(hdr->addr2, hw->wiphy->perm_addr, ETH_ALEN);
	memcpy(hdr->addr3, sta->addr, ETH_ALEN);

	*IEEE80211_SKB_CB(skb) = *info;
	ieee80211_tx_status_irqsafe(hw, skb);
}
#endif

/* 3.10 has no skb_put_padto(); in linux-4.2 it returns 0 on success, negative on error */
#ifndef skb_put_padto
static inline int skb_put_padto(struct sk_buff *skb, unsigned int len)
{
	unsigned int size = skb->len;

	if (len <= size)
		return 0;
	if (skb_pad(skb, len - size))
		return -ENOMEM;
	__skb_put(skb, len - size);
	return 0;
}
#endif

/* 3.10 has no dev_err_once() or dev_alloc_pages() (also called from a tasklet -> GFP_ATOMIC) */
#ifndef dev_err_once
#define dev_err_once(dev, fmt, ...)	dev_err(dev, fmt, ##__VA_ARGS__)
#endif

#ifndef dev_alloc_pages
static inline struct page *dev_alloc_pages(unsigned int order)
{
	return alloc_pages(GFP_ATOMIC | __GFP_NOWARN | __GFP_COMP, order);
}
#endif

/* skb_add_rx_frag is not exported by the THEA1200 kernel -> inline copy of the 3.10 version */
static inline void mt7601u_skb_add_rx_frag(struct sk_buff *skb, int i,
					   struct page *page, int off,
					   int size, unsigned int truesize)
{
	skb_fill_page_desc(skb, i, page, off, size);
	skb->len += size;
	skb->data_len += size;
	skb->truesize += truesize;
}
#define skb_add_rx_frag mt7601u_skb_add_rx_frag

/* usb_poison_urb is not exported by the THEA1200 kernel -> usb_kill_urb */
#define usb_poison_urb(urb)	usb_kill_urb(urb)

/* 3.10 has no ieee80211_hw_set() or short flag names */
#ifndef ieee80211_hw_set
#define ieee80211_hw_set(hw, f)		((hw)->flags |= (f))
#endif
#define SIGNAL_DBM			IEEE80211_HW_SIGNAL_DBM
#define PS_NULLFUNC_STACK		IEEE80211_HW_PS_NULLFUNC_STACK
#define SUPPORTS_HT_CCK_RATES		IEEE80211_HW_SUPPORTS_HT_CCK_RATES
#define AMPDU_AGGREGATION		IEEE80211_HW_AMPDU_AGGREGATION
#define SUPPORTS_RC_TABLE		IEEE80211_HW_SUPPORTS_RC_TABLE

/* 3.10 does not know this wiphy feature */
#ifndef NL80211_FEATURE_ACTIVE_MONITOR
#define NL80211_FEATURE_ACTIVE_MONITOR	0
#endif

/* 3.10 has no devm_kmemdup() */
#ifndef devm_kmemdup
static inline void *devm_kmemdup(struct device *dev, const void *src,
				 size_t len, gfp_t gfp)
{
	void *dst = devm_kmalloc(dev, len, gfp);
	if (dst)
		memcpy(dst, src, len);
	return dst;
}
#endif

#endif /* MT7601U_COMPAT310_H */
