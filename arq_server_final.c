#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_PACKETS 100

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket error");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind error");
        exit(1);
    }

    listen(server_fd, 5);

    printf("Waiting for sender...\n");

    addr_len = sizeof(client_addr);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client_addr,
                       &addr_len);

    int packets;
    int lost_count;
    int lost[MAX_PACKETS];

    recv(client_fd, &packets, sizeof(packets), 0);

    recv(client_fd, &lost_count, sizeof(lost_count), 0);

    recv(client_fd,
         lost,
         sizeof(int) * lost_count,
         0);

    /* Timing metadata used only for reporting. */
    float tp, tt;
    recv(client_fd, &tp, sizeof(tp), 0);
    recv(client_fd, &tt, sizeof(tt), 0);
    float rtt = 2 * (tp + tt);
    float current_time = 1;
    float sent_at[2 * packets + 1];
    int received_packet[2 * packets + 1];
    int dropped[2 * packets + 1];
    int events = 0, timeouts = 0;

    /*
       first_attempt[i] = 1 means that the first
       transmission of packet i should be lost.
    */

    int first_attempt[MAX_PACKETS] = {0};

    for (int i = 0; i < lost_count; i++)
    {
        first_attempt[lost[i]] = 1;
    }

    while (1)
    {
        int packet;

        int bytes = recv(client_fd,
                         &packet,
                         sizeof(packet),
                         0);

        if (bytes <= 0)
            break;

        sent_at[events] = current_time;
        received_packet[events] = packet;
        dropped[events] = first_attempt[packet] == 1;
        events++;

        /*
           If this packet is specified as lost,
           drop ONLY its first transmission.

           The retransmission will be accepted.
        */

        if (first_attempt[packet] == 1)
        {

            first_attempt[packet] = 0;
            current_time += 3 * rtt;
            timeouts++;

            /*
               No ACK is sent.
            */

            continue;
        }

        /*
           Packet successfully received.
        */

        int ack = packet;

        send(client_fd,
             &ack,
             sizeof(ack),
             0);

        current_time += rtt;
    }

    printf("\n========== COMPLETE PROCESS (RECEIVER) ==========\n");
    for (int i = 0; i < events; i++)
    {
        int packet = received_packet[i];
        int retry = i > 0 && dropped[i - 1] && received_packet[i - 1] == packet;
        printf("t = %.2f ms : Packet %d %s by sender\n", sent_at[i], packet,
               retry ? "retransmitted" : "sent");
        printf("              Sender timer %s (%.2f ms)\n",
               retry ? "restarted" : "started", 3 * rtt);
        if (dropped[i])
        {
            printf("t = %.2f ms : Packet %d dropped; no ACK\n", sent_at[i] + tt + tp, packet);
            printf("t = %.2f ms : Sender timer expired\n", sent_at[i] + 3 * rtt);
        }
        else
        {
            printf("t = %.2f ms : Packet %d accepted; ACK %d sent\n",
                   sent_at[i] + tt + tp, packet, packet);
            printf("t = %.2f ms : ACK %d reaches sender; timer stopped\n",
                   sent_at[i] + rtt, packet);
        }
    }
    printf("Timeout duration        : %.2f ms\n", 3 * rtt);
    printf("Timers started          : %d\n", events);
    printf("Timers expired          : %d\n", timeouts);
    printf("Total transmission time : %.2f ms\n", current_time - 1);
    printf("================================================\n");

    close(client_fd);
    close(server_fd);

    return 0;
}


