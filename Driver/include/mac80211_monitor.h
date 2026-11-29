#ifndef WLAN_DRIVER_H
#define WLAN_DRIVER_H

#include <linux/types.h>
#include <linux/netdevice.h>
#include <net/mac80211.h>

#define MAC_LEN 6

/* Per-interface private data */
struct mon_vif_priv
{
    struct net_device *ndev;
    u64 tx_packets;
    u64 tx_bytes;
};

#endif
