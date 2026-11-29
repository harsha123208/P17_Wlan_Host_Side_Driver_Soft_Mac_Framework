#include <linux/kernel.h>
#include <linux/skbuff.h>
#include <linux/string.h>
#include <linux/etherdevice.h>
#include <net/mac80211.h>

#include "Wlan_Driver.h"
#include "tx.h"
#include "rx.h"

void mon_tx(struct ieee80211_hw *hw,struct ieee80211_tx_control *control,struct sk_buff *skb)
{
    struct ieee80211_tx_info *info=NULL;
    struct ieee80211_vif *vif=NULL;
    struct mon_vif_priv *vpriv=NULL;
    struct ieee80211_hdr *hdr=NULL;
    struct sk_buff *rx_skb=NULL;

    unsigned int len=0;
    unsigned int header_len=0;
    unsigned int payload_len=0;

    u16 fc=0;
    u16 type=0;

    if (!skb)
        return;

    /* Get TX metadata from SKB */
    info = IEEE80211_SKB_CB(skb);

    /* Identify originating interface */
    vif = info->control.vif;

    if (!vif) {
        pr_err("MON: VIF pointer is NULL\n");
        ieee80211_free_txskb(hw, skb);
        return;
    }

    /* Access per-interface private structure */
    vpriv = (void *)vif->drv_priv;

    /* Copy the transmitted SKB for RX loopback */
    rx_skb = skb_copy(skb, GFP_ATOMIC);

    if (!rx_skb) {
        pr_err("MON: skb_copy failed\n");
        ieee80211_free_txskb(hw, skb);
        return;
    }

    len = skb->len;

    /* Special handling for wlan2 */
    if (vpriv->ndev &&strcmp(vpriv->ndev->name, "wlan2") == 0) {

        vpriv->tx_packets++;
        vpriv->tx_bytes += len;

        dev_sw_netstats_tx_add(vpriv->ndev, 1, len);

        pr_info("tx bytes = %u\n", skb->len);

        ieee80211_free_txskb(hw, skb);

        mon_rx(hw, rx_skb);
        return;
    }

    /* Identify frame type */
    if (skb->len >= 2) {

        hdr = (struct ieee80211_hdr *)skb->data;

        fc = le16_to_cpu(hdr->frame_control);
        type = fc & IEEE80211_FCTL_FTYPE;

        switch (type) {

        case IEEE80211_FTYPE_MGMT:
            pr_info("MON: TX Frame Type = MANAGEMENT\n");
            break;

        case IEEE80211_FTYPE_CTL:
            pr_info("MON: TX Frame Type = CONTROL\n");
            break;

        case IEEE80211_FTYPE_DATA:

            pr_info("MON: TX Frame Type = DATA\n");

            header_len = ieee80211_hdrlen(fc);

            pr_info("MON: Frame Control = 0x%04x\n", fc);

            pr_info("MON: Destination MAC = %pM\n", hdr->addr1);
            pr_info("MON: Source MAC = %pM\n", hdr->addr2);
            pr_info("MON: BSSID = %pM\n", hdr->addr3);

            pr_info("MON: Sequence Number = %u\n",
                    le16_to_cpu(hdr->seq_ctrl) >> 4);

            pr_info("MON: Frame Length = %u bytes\n", skb->len);

            if (skb->len >= header_len) {

                payload_len = skb->len - header_len;

                pr_info("MON: Payload Length = %u bytes\n",
                        payload_len);

                pr_info("MON: Payload = %.*s\n",
                        (int)payload_len,
                        (char *)(skb->data + header_len));

            } else {

                pr_err("MON: Invalid DATA frame length\n");
            }

            break;

        default:
            pr_info("MON: TX Frame Type = UNKNOWN/EXTENSION\n");
            break;
        }

    } else {

        pr_err("MON: Invalid frame length\n");
    }

    /* Update per-interface statistics */
    vpriv->tx_packets++;
    vpriv->tx_bytes += len;

    /* Update network-device statistics */
    if (vpriv->ndev)
        dev_sw_netstats_tx_add(vpriv->ndev, 1, len);

    pr_info("MON: Interface = %s\n",vpriv->ndev ? vpriv->ndev->name : "unknown");

    pr_info("MON: TX packets = %llu\n",(unsigned long long)vpriv->tx_packets);

    pr_info("MON: TX bytes = %llu\n",(unsigned long long)vpriv->tx_bytes);

    /* Free original TX SKB */
    ieee80211_free_txskb(hw, skb);

    /* Pass copied packet to RX */
    mon_rx(hw, rx_skb);
}
