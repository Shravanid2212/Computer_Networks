#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <math.h>
#define PORT 8080

#define MAX_PACKETS 10000

/* Reporting only: preserve the original simulated ACK timing. */
struct event {
    float time;
    int packet;
    int kind; /* 0 = send, 1 = receiver arrival, 2 = ACK at sender */
};

static int compare_events(const void *a, const void *b)
{
    const struct event *x = a, *y = b;
    if (x->time < y->time) return -1;
    if (x->time > y->time) return 1;
    if (x->packet != y->packet) return x->packet - y->packet;
    return x->kind - y->kind;
}

static void print_timeline(int total_packets, float tp,
                           const float send_time[], const float ack_time[])
{
    static struct event events[3 * MAX_PACKETS];
    int count = 0, transmitted = 0, acknowledged = 0;
    for (int i = 1; i <= total_packets; i++) {
        events[count++] = (struct event){send_time[i], i, 0};
        events[count++] = (struct event){send_time[i] + tp, i, 1};
        events[count++] = (struct event){ack_time[i], i, 2};
    }
    qsort(events, count, sizeof(events[0]), compare_events);
    printf("\n================ COMPLETE PROCESS ================\n");
    printf("%-10s %-25s %11s %11s %12s\n",
           "Time(ms)", "Event", "Transmitted", "Outstanding", "Acknowledged");
    for (int j = 0; j < count; j++) {
        struct event e = events[j];
        char event[64];
        if (e.kind == 0) {
            transmitted++;
            snprintf(event, sizeof(event), "Packet %d sent", e.packet);
        } else if (e.kind == 1) {
            snprintf(event, sizeof(event), "P%d received; ACK sent", e.packet);
        } else {
            acknowledged++;
            snprintf(event, sizeof(event), "ACK %d received", e.packet);
        }
        printf("%-10.2f %-25s %11d %11d %12d\n", e.time, event,
               transmitted, transmitted - acknowledged, acknowledged);
    }
    printf("==================================================\n");
}

int main()
{
    int sock;
    struct sockaddr_in server_addr;
    float tp, tt, a, max_packets, end_time;
    int n, power, window_size, total_packets, total_transmissions, total_acks;
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("Socket error"); exit(1); }
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    { perror("Connection error"); exit(1); }
    printf("Enter propagation time (tp): ");
    scanf("%f", &tp);
    printf("Enter transmission time (tt): ");
    scanf("%f", &tt);
    if (tt <= 0) {
        printf("Transmission time must be greater than 0.\n");
        close(sock); return 0;
    }
    a = tp / tt;
    max_packets = 1 + 2 * a;
    if (!isfinite(max_packets) || tp < 0 || max_packets >= MAX_PACKETS) {
        fprintf(stderr, "Invalid timing or packet count exceeds array capacity.\n");
        close(sock); return 1;
    }
    n = (int)floor(log2(max_packets));
    power = 1 << n;
    window_size = (int)floor(fmin(max_packets, power));
    total_packets = (int)floor(max_packets);
    total_transmissions = 0;
    total_acks = 0;

    /* Send configuration before transmitting packets. */
    send(sock, &tp, sizeof(tp), 0);
    send(sock, &tt, sizeof(tt), 0);
    send(sock, &a, sizeof(a), 0);
    send(sock, &max_packets, sizeof(max_packets), 0);
    send(sock, &n, sizeof(n), 0);
    send(sock, &power, sizeof(power), 0);
    send(sock, &window_size, sizeof(window_size), 0);
    send(sock, &total_packets, sizeof(total_packets), 0);

    float send_time[MAX_PACKETS], ack_time[MAX_PACKETS];
    int base = 1, next_packet = 1;
    float sender_free = 1.0;
    float ack_delay = 2 * tp;

    while (base <= total_packets) {
        /* Fill the window with actual logical packet numbers. */
        while (next_packet <= total_packets &&
               next_packet < base + window_size) {
            int packet = next_packet;
            if (send(sock, &packet, sizeof(packet), 0) != sizeof(packet))
                goto incomplete;
            send_time[packet] = sender_free;
            sender_free += tt;
            total_transmissions++;
            next_packet++;
        }

        /* Block until a real ACK arrives from the receiver. */
        int ack;
        if (recv(sock, &ack, sizeof(ack), MSG_WAITALL) != sizeof(ack))
            goto incomplete;

        if (ack == base) {
            ack_time[ack] = send_time[ack] + ack_delay;
            if (ack_time[ack] > sender_free)
                sender_free = ack_time[ack];
            total_acks++;
            base++;  /* Slide ONLY after receiving the expected ACK. */
        } else {
            fprintf(stderr, "Unexpected ACK %d; expected %d.\n", ack, base);
            goto incomplete;
        }
    }
    end_time = ack_time[total_packets];

    /* Send final statistics and simulated timestamps for reporting. */
    send(sock, &total_transmissions, sizeof(total_transmissions), 0);
    send(sock, &total_acks, sizeof(total_acks), 0);
    send(sock, &end_time, sizeof(end_time), 0);
    for (int i = 1; i <= total_packets; i++) {
        send(sock, &send_time[i], sizeof(float), 0);
        send(sock, &ack_time[i], sizeof(float), 0);
    }

    printf("\n====================================\n");
    printf("       SLIDING WINDOW PROTOCOL\n");
    printf("====================================\n");
    printf("Propagation time (tp)       : %.2f ms\n", tp);
    printf("Transmission time (tt)      : %.2f ms\n", tt);
    printf("a = tp / tt                 : %.2f\n", a);
    printf("Maximum packets (1 + 2a)    : %.2f\n", max_packets);
    printf("Number of bits (n)          : %d\n", n);
    printf("2^n                         : %d\n", power);
    printf("Window size                 : %d\n", window_size);
    printf("Total packets               : %d\n", total_packets);
    printf("Total transmissions         : %d\n", total_transmissions);
    printf("Total ACKs received         : %d\n", total_acks);
    printf("Process ends at             : %.2f ms\n", end_time);
    printf("====================================\n");
    print_timeline(total_packets, tp, send_time, ack_time);
    close(sock);
    return 0;
incomplete:
    fprintf(stderr, "Incomplete packet or ACK exchange.\n");
    close(sock);
    return 1;
}
