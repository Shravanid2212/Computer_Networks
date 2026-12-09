#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_PACKETS 100

int main()
{
    int sock;
    struct sockaddr_in server_addr;

    float tp, tt;
    int packets;
    int lost_count;
    int lost[MAX_PACKETS];

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket error");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    if (connect(sock,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("Connection error");
        exit(1);
    }

    printf("Enter propogation time (tp): ");
    scanf("%f", &tp);

    
    printf("Enter transmission time (tt): ");
    scanf("%f", &tt);

    printf("Enter number of packets: ");
    scanf("%d", &packets);

    printf("Enter number of lost packets: ");
    scanf("%d", &lost_count);

    printf("Enter lost packet numbers:\n");

    for (int i = 0; i < lost_count; i++)
    {
        scanf("%d", &lost[i]);
    }

    /*
       Send information to server.
    */

    send(sock,
         &packets,
         sizeof(packets),
         0);

    send(sock,
         &lost_count,
         sizeof(lost_count),
         0);

    send(sock,
         lost,
         sizeof(int) * lost_count,
         0);

    /* Timing metadata for receiver-side reporting only. */
    send(sock, &tp, sizeof(tp), 0);
    send(sock, &tt, sizeof(tt), 0);

    /*
       Calculate RTT.
    */

    float rtt = 2 * (tp + tt);

    /*
       Clock starts at t = 1 ms.
    */

    float current_time = 1;

    int retransmissions = 0;

    /* Store timing information for the final timeline. */
    float sent_at[packets + 1], ack_at[packets + 1];
    float retry_at[packets + 1];
    int was_lost[packets + 1];

    for (int i = 1; i <= packets; i++)
    {
        int is_lost = 0;

        /*
           Check whether packet i is lost.
        */

        for (int j = 0; j < lost_count; j++)
        {
            if (lost[j] == i)
            {
                is_lost = 1;
                break;
            }
        }

        int packet = i;
        int ack;

        /*
           -------------------------
           FIRST TRANSMISSION
           -------------------------
        */

        float start = current_time;
        sent_at[i] = start;
        was_lost[i] = is_lost;

        send(sock,
             &packet,
             sizeof(packet),
             0);

        if (!is_lost)
        {
            /*
               Normal packet:
               1 RTT
            */

            recv(sock,
                 &ack,
                 sizeof(ack),
                 0);

            current_time += rtt;

        }
        else
        {
            /*
               LOST PACKET
               
               Timer starts from the instant
               the lost packet is sent.

               Wait 3 RTT.
            */

            float timeout = 3 * rtt;

            current_time += timeout;
            retry_at[i] = current_time;

            /*
               Retransmission
            */

            send(sock,
                 &packet,
                 sizeof(packet),
                 0);

            recv(sock,
                 &ack,
                 sizeof(ack),
                 0);

            /*
               Retransmitted packet takes
               1 RTT.
            */

            current_time += rtt;

            retransmissions++;

        }

        ack_at[i] = current_time;

    }

    printf("\n========== COMPLETE PROCESS (SENDER) ==========\n");
    for (int i = 1; i <= packets; i++)
    {
        printf("t = %.2f ms : Packet %d sent\n", sent_at[i], i);
        printf("              Timer started (3 RTT = %.2f ms)\n", 3 * rtt);
        if (was_lost[i])
        {
            printf("              Packet %d lost; no ACK\n", i);
            printf("t = %.2f ms : Timer expired\n", retry_at[i]);
            printf("t = %.2f ms : Packet %d retransmitted\n", retry_at[i], i);
            printf("              Timer restarted (%.2f ms)\n", 3 * rtt);
        }
        printf("t = %.2f ms : ACK %d received; timer stopped\n", ack_at[i], i);
    }
    printf("Timeout duration        : %.2f ms\n", 3 * rtt);
    printf("Timers started          : %d\n", packets + retransmissions);
    printf("Timers expired          : %d\n", retransmissions);
    printf("Total transmission time : %.2f ms\n", current_time - 1);
    printf("==============================================\n");

    close(sock);

    return 0;
}
