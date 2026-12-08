
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>

#define PORT 8080

/* Display-only timer: does not control retransmission. */
static double elapsed_ms(struct timespec start)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec - start.tv_sec) * 1000.0 +
           (now.tv_nsec - start.tv_nsec) / 1000000.0;
}

int main()
{
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;

    socklen_t client_len = sizeof(client_addr);

    int window_size;
    int total_packets;
    int loss_n;

    int expected = 1;
    int next_loss;

    int *dropped;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("Socket error");
        return 1;
    }

    int opt = 1;

    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind error");
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, 1) < 0)
    {
        perror("Listen error");
        close(server_sock);
        return 1;
    }

    printf("GBN Server waiting for client...\n");

    client_sock = accept(server_sock,
                         (struct sockaddr *)&client_addr,
                         &client_len);

    if (client_sock < 0)
    {
        perror("Accept error");
        close(server_sock);
        return 1;
    }

    recv(client_sock, &window_size, sizeof(window_size), 0);
    recv(client_sock, &total_packets, sizeof(total_packets), 0);
    recv(client_sock, &loss_n, sizeof(loss_n), 0);

    dropped = calloc(total_packets + 1, sizeof(int));

    if (dropped == NULL)
    {
        printf("Memory allocation failed.\n");
        close(client_sock);
        close(server_sock);
        return 1;
    }

    next_loss = loss_n;

    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);

    printf("\n====================================\n");
    printf("             GBN SERVER\n");
    printf("====================================\n");

    printf("Window size   : %d\n", window_size);
    printf("Total packets : %d\n", total_packets);
    printf("Loss parameter: %d\n", loss_n);

    while (1)
    {
        int packet;
        int type;

        if (recv(client_sock, &packet, sizeof(packet), 0) <= 0)
            break;

        if (packet == -1)
        {
            printf("\nTransmission completed.\n");
            break;
        }

        if (recv(client_sock, &type, sizeof(type), 0) <= 0)
            break;

        printf("\n[%.3f ms] Received packet %d (%s)\n",
               elapsed_ms(start), packet,
               type == 1 ? "new transmission" : "retransmission");

        /*
           Simulate the designated loss only once.
        */

        if (packet == next_loss && !dropped[packet])
        {
            dropped[packet] = 1;

            printf("[%.3f ms] SIMULATED LOSS: Packet %d dropped.\n",
                   elapsed_ms(start), packet);

            next_loss += loss_n - 1;

            continue;
        }

        /*
           Process packets in order.
        */

        if (packet == expected)
        {
            printf("Packet %d accepted.\n", packet);

            expected++;

            printf("[%.3f ms] ACK %d generated.\n", elapsed_ms(start), packet);
        }
        else if (packet > expected)
        {
            printf("Packet %d discarded; waiting for %d.\n",
                   packet, expected);

            printf("[%.3f ms] Duplicate ACK %d generated.\n",
                   elapsed_ms(start), expected - 1);
        }
        else
        {
            printf("Duplicate packet %d received.\n", packet);

            printf("[%.3f ms] ACK %d generated.\n", elapsed_ms(start), expected - 1);
        }
    }

    printf("\nElapsed receiver time: %.3f ms\n", elapsed_ms(start));

    free(dropped);

    close(client_sock);
    close(server_sock);

    return 0;
}

