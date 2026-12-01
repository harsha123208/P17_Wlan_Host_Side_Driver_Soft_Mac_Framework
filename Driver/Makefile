obj-m += mac80211_monitor.o

mac80211_monitor-y := src/mac80211_monitor.o \
                      src/tx.o \
                      src/rx.o

ccflags-y += -I$(src)/include

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
