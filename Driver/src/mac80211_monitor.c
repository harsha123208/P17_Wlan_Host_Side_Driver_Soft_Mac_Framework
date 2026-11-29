#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/skbuff.h>
#include <linux/etherdevice.h>
#include <linux/netdevice.h>
#include <linux/string.h>
#include <net/mac80211.h>
#include <net/cfg80211.h>

#include "mac80211_monitor.h"
#include "tx.h"
#include "rx.h"

/* Driver MAC address */
u8 mac_addr[MAC_LEN] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};

static struct ieee80211_hw *mon_hw = NULL;
static struct platform_device *mon_pdev = NULL;

/* Supported channels */
static struct ieee80211_channel mon_channels[] = {
    { .band = NL80211_BAND_2GHZ, .center_freq = 2412, .hw_value = 1 },
    { .band = NL80211_BAND_2GHZ, .center_freq = 2417, .hw_value = 2 },
    { .band = NL80211_BAND_2GHZ, .center_freq = 2422, .hw_value = 3 },
    { .band = NL80211_BAND_2GHZ, .center_freq = 2427, .hw_value = 4 },
    { .band = NL80211_BAND_2GHZ, .center_freq = 2432, .hw_value = 5 },
    { .band = NL80211_BAND_2GHZ, .center_freq = 2437, .hw_value = 6 },
};

/* Supported rates */
static struct ieee80211_rate mon_rates[] = {
    { .bitrate = 10,  .hw_value = 0 },
    { .bitrate = 20,  .hw_value = 1 },
    { .bitrate = 55,  .hw_value = 2 },
    { .bitrate = 110, .hw_value = 3 },
};

/* Supported band */
static struct ieee80211_supported_band mon_band = {
    .channels = mon_channels,
    .n_channels = ARRAY_SIZE(mon_channels),

    .bitrates = mon_rates,
    .n_bitrates = ARRAY_SIZE(mon_rates),

    .ht_cap.ht_supported = false,
};

/* Start callback */
static int mon_start(struct ieee80211_hw *hw)
{
    pr_info("monitor: driver started\n");

    return 0;
}

/* Stop callback */
static void mon_stop(struct ieee80211_hw *hw, bool suspend)
{
    pr_info("Hardware stopped\n");
}

/* Add interface callback */
static int mon_add_interface(struct ieee80211_hw *hw,struct ieee80211_vif *vif)
{
    struct wireless_dev *wdev = NULL;
    struct net_device *ndev = NULL;
    struct mon_vif_priv *vpriv = (void *)vif->drv_priv;

    pr_info("interface created\n");

    if (vif->type == NL80211_IFTYPE_MONITOR)
        pr_info("Mode: monitor\n");
    else if (vif->type == NL80211_IFTYPE_STATION)
        pr_info("Mode: station mode\n");

    wdev = ieee80211_vif_to_wdev(vif);

    if (!wdev) {
        pr_err("Monitor wdev is NULL\n");
        return 0;
    }

    ndev = wdev->netdev;

    if (!ndev) {
        pr_err("Monitor netdev is NULL\n");
        return 0;
    }

    vpriv->ndev = ndev;
    vpriv->tx_packets = 0;
    vpriv->tx_bytes = 0;

    pr_info("Interface name = %s\n", ndev->name);
    pr_info("netdev MAC = %pM\n", ndev->dev_addr);
    pr_info("Permanent MAC = %pM\n", ndev->perm_addr);

    return 0;
}

/* Remove interface callback */
static void mon_remove_interface(struct ieee80211_hw *hw,struct ieee80211_vif *vif)
{
    struct mon_vif_priv *vpriv = (void *)vif->drv_priv;

    if (vpriv->ndev)
        pr_info("Interface: %s\n", vpriv->ndev->name);

    vpriv->ndev = NULL;
    vpriv->tx_packets = 0;
    vpriv->tx_bytes = 0;

    pr_info("monitor: monitor interface removed\n");
}

/* Configuration callback */
static int mon_config(struct ieee80211_hw *hw,u32 changed)
{
    struct ieee80211_conf *conf = &hw->conf;

    if (changed & IEEE80211_CONF_CHANGE_CHANNEL) {

        pr_info("monitor: Channel configuration changed\n");

        if (conf->chandef.chan) {

            pr_info("monitor: Frequency = %d MHz\n",
                    conf->chandef.chan->center_freq);

            pr_info("monitor: Center Frequency = %d MHz\n",
                    conf->chandef.center_freq1);

            pr_info("monitor: Hw value = %d\n",
                    conf->chandef.chan->hw_value);
        }

    } else if (changed) {

        pr_info("monitor: Other configuration changed: 0x%x\n",
                changed);

    } else {

        pr_info("monitor: No configuration changes\n");
    }

    return 0;
}

/* Configure filter callback */
static void mon_configure_filter(struct ieee80211_hw *hw,unsigned int changed_flags,unsigned int *total_flags,u64 multicast)
{
    *total_flags = 0;

    pr_info("monitor: configure_filter called\n");
}

/* mac80211 operations */
static const struct ieee80211_ops mon_ops = {
    .tx                 = mon_tx,
    .start              = mon_start,
    .stop               = mon_stop,
    .config             = mon_config,
    .add_interface       = mon_add_interface,
    .remove_interface    = mon_remove_interface,
    .configure_filter    = mon_configure_filter,
    .wake_tx_queue       = ieee80211_handle_wake_tx_queue,

    .add_chanctx        = ieee80211_emulate_add_chanctx,
    .remove_chanctx     = ieee80211_emulate_remove_chanctx,
    .change_chanctx     = ieee80211_emulate_change_chanctx,
};

/* Module initialization */
static int __init mon_init(void)
{
    int ret = 0;

    pr_info("monitor: initializing dummy WLAN driver\n");

    /* Register dummy platform device */
    mon_pdev = platform_device_register_simple(
                    "monitor-dummy", -1, NULL, 0);

    if (IS_ERR(mon_pdev)) {
        ret = PTR_ERR(mon_pdev);
        mon_pdev = NULL;

        pr_err("Platform device registration failed: %d\n", ret);
        return ret;
    }

    /* Allocate mac80211 hardware */
    mon_hw = ieee80211_alloc_hw(0, &mon_ops);

    if (!mon_hw) {
        pr_err("monitor: ieee80211_alloc_hw failed\n");
        ret = -ENOMEM;
        goto err_pdev;
    }

    /* Associate hardware with platform device */
    SET_IEEE80211_DEV(mon_hw, &mon_pdev->dev);

    /* Set permanent MAC address */
    SET_IEEE80211_PERM_ADDR(mon_hw, mac_addr);

    /* Supported interface modes */
    mon_hw->wiphy->interface_modes =
        BIT(NL80211_IFTYPE_MONITOR) |
        BIT(NL80211_IFTYPE_STATION);

    /* Supported band */
    mon_hw->wiphy->bands[NL80211_BAND_2GHZ] = &mon_band;

    /* Disable virtual monitor */
    ieee80211_hw_set(mon_hw, NO_VIRTUAL_MONITOR);

    /* Private data size for each interface */
    mon_hw->vif_data_size = sizeof(struct mon_vif_priv);

    /* Register hardware with mac80211 */
    ret = ieee80211_register_hw(mon_hw);

    if (ret) {
        pr_err("monitor: register_hw failed: %d\n", ret);
        goto err_free_hw;
    }

    pr_info("monitor: registered successfully\n");

    return 0;

err_free_hw:
    ieee80211_free_hw(mon_hw);
    mon_hw = NULL;

err_pdev:
    platform_device_unregister(mon_pdev);
    mon_pdev = NULL;

    return ret;
}

/* Module exit */
static void __exit mon_exit(void)
{
    pr_info("monitor: unregistering driver\n");

    if (mon_hw) {
        ieee80211_unregister_hw(mon_hw);
        ieee80211_free_hw(mon_hw);
        mon_hw = NULL;
    }

    if (mon_pdev) {
        platform_device_unregister(mon_pdev);
        mon_pdev = NULL;
    }

    pr_info("monitor: driver removed\n");
}

module_init(mon_init);
module_exit(mon_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Harsha");
MODULE_DESCRIPTION("Linux 6.13 Dummy mac80211 Monitor Driver");
