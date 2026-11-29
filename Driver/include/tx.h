#ifndef TX_H
#define TX_H

#include <net/mac80211.h>

void mon_tx(struct ieee80211_hw *hw,
            struct ieee80211_tx_control *control,
            struct sk_buff *skb);

#endif
