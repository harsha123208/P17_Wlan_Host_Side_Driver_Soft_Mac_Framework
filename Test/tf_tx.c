
#include <stdio.h>
#include <string.h>
#include <pcap.h>

#define IFACE "mon0"
#define PACKET_SIZE 1500

int main(void)
{
    pcap_t *handle;
    char errbuf[PCAP_ERRBUF_SIZE] = {0};
    unsigned char packet[PACKET_SIZE];

    memset(packet, 0, sizeof(packet));

    /* Radiotap header */
    packet[0] = 0x00;
    packet[1] = 0x00;
    packet[2] = 0x08;
    packet[3] = 0x00;

    /* IEEE 802.11 Data frame */
    packet[8] = 0x08;
    packet[9] = 0x00;

    /* Destination */
    memset(&packet[12], 0xff, 6);

    /* Source */
    unsigned char src[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};
    memcpy(&packet[18], src, 6);

    /* BSSID */
    unsigned char bssid[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x66};
    memcpy(&packet[24], bssid, 6);

    /* Sequence number */
    packet[30] = 0x00;
    packet[31] = 0x00;

    /* Payload */
    memset(&packet[32], 'A', PACKET_SIZE - 32);

    handle = pcap_open_live(IFACE, 65535, 1, 1000, errbuf);

    if (handle == NULL)
    {
        fprintf(stderr, "%s\n", errbuf);
        return 1;
    }

    if (pcap_datalink(handle) != DLT_IEEE802_11_RADIO)
    {
        fprintf(stderr, "Radiotap format not supported\n");
        pcap_close(handle);
        return 1;
    }

    while (1)
    {
        if (pcap_inject(handle, packet, sizeof(packet)) < 0)
        {
            printf("TX error: %s\n", pcap_geterr(handle));
            break;
        }
    }

    pcap_close(handle);
    return 0;
}
