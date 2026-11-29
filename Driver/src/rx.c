#include <linux/kernel.h>
#include <linux/skbuff.h>
#include <linux/string.h>
#include <net/mac80211.h>

#include "rx.h"

void mon_rx(struct ieee80211_hw *hw,struct sk_buff *skb)
{
    struct ieee80211_rx_status *rx_status=NULL;

    if (!skb) {
        pr_err("MON: Invalid RX packet or interface\n");
        return;
    }

    rx_status = IEEE80211_SKB_RXCB(skb);

    memset(rx_status, 0, sizeof(*rx_status));

    rx_status->band = NL80211_BAND_2GHZ;
    rx_status->freq = 2412;

    pr_info("MON: Passing packet to mac80211 RX\n");

    ieee80211_rx(hw, skb);
}
