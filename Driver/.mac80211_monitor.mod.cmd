savedcmd_mac80211_monitor.mod := printf '%s\n'   src/mac80211_monitor.o src/tx.o src/rx.o | awk '!x[$$0]++ { print("./"$$0) }' > mac80211_monitor.mod
