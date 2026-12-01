
#include <stdio.h>
#include <pcap.h>

#define IFACE "wlan3"

int main(void)
{
    pcap_t *handle;
    char errbuf[PCAP_ERRBUF_SIZE] = {0};

    handle = pcap_open_live(IFACE, 65535, 1, 1000, errbuf);

    if (handle == NULL)
    {
        printf("%s\n", errbuf);
        return 1;
    }

    if (pcap_datalink(handle) != DLT_IEEE802_11_RADIO)
    {
        printf("Radiotap format not supported\n");
        pcap_close(handle);
        return 1;
    }
    if (pcap_setnonblock(handle, 1, errbuf) == -1)
{
    printf("Non-blocking failed: %s\n", errbuf);
    pcap_close(handle);
    return 1;
}
    while (1)
    {
        struct pcap_pkthdr *header=NULL;
        const unsigned char *packet=NULL;

        int ret = pcap_next_ex(handle, &header, &packet);

        if (ret == 1)
        {
            /* Packet received; intentionally no printing */
            printf("packet is received\n");
        }
        else if (ret == -1)
        {
            printf("RX error: %s\n", pcap_geterr(handle));
            break;
        }
        else if (ret == -2)
        {
            printf("ret=%d\n",ret);
            break;
        }
      printf("ret=%d\n",ret);
    }

    pcap_close(handle);
    return 0;
}
