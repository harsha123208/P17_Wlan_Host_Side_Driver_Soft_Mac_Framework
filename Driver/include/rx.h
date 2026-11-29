#ifndef RX_H
#define RX_H

#include <net/mac80211.h>

void mon_rx(struct ieee80211_hw *hw,
            struct sk_buff *skb);

#endif
