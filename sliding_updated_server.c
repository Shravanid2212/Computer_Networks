#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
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
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len;
    float tp, tt, a, max_packets, end_time;
    int n, power, window_size, total_packets, total_transmissions, total_acks;
    float send_time[MAX_PACKETS], ack_time[MAX_PACKETS];
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("Socket error"); exit(1); }
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    { perror("Bind error"); exit(1); }
    listen(server_fd, 5);
    printf("Waiting for client...\n");
    addr_len = sizeof(client_addr);
    client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd < 0) { perror("Accept error"); exit(1); }
    printf("Client connected.\n\n");
    if (recv(client_fd, &tp, sizeof(tp), MSG_WAITALL) != sizeof(tp)) goto incomplete;
    if (recv(client_fd, &tt, sizeof(tt), MSG_WAITALL) != sizeof(tt)) goto incomplete;
    if (recv(client_fd, &a, sizeof(a), MSG_WAITALL) != sizeof(a)) goto incomplete;
    if (recv(client_fd, &max_packets, sizeof(max_packets), MSG_WAITALL) != sizeof(max_packets)) goto incomplete;
    if (recv(client_fd, &n, sizeof(n), MSG_WAITALL) != sizeof(n)) goto incomplete;
    if (recv(client_fd, &power, sizeof(power), MSG_WAITALL) != sizeof(power)) goto incomplete;
    if (recv(client_fd, &window_size, sizeof(window_size), MSG_WAITALL) != sizeof(window_size)) goto incomplete;
    if (recv(client_fd, &total_packets, sizeof(total_packets), MSG_WAITALL) != sizeof(total_packets)) goto incomplete;
    if (total_packets < 1 || total_packets >= MAX_PACKETS ||
        window_size < 1 || window_size > total_packets) goto incomplete;

    /* Receive each logical packet and return its actual ACK. */
    for (int expected = 1; expected <= total_packets; expected++) {
        int packet;
        if (recv(client_fd, &packet, sizeof(packet), MSG_WAITALL) != sizeof(packet))
            goto incomplete;
        if (packet != expected) goto incomplete;
        int ack = packet;
        if (send(client_fd, &ack, sizeof(ack), 0) != sizeof(ack))
            goto incomplete;
    }

    if (recv(client_fd, &total_transmissions, sizeof(total_transmissions), MSG_WAITALL) != sizeof(total_transmissions)) goto incomplete;
    if (recv(client_fd, &total_acks, sizeof(total_acks), MSG_WAITALL) != sizeof(total_acks)) goto incomplete;
    if (recv(client_fd, &end_time, sizeof(end_time), MSG_WAITALL) != sizeof(end_time)) goto incomplete;

    if (total_packets < 1 || total_packets >= MAX_PACKETS) goto incomplete;
    for (int i = 1; i <= total_packets; i++) {
        if (recv(client_fd, &send_time[i], sizeof(float), MSG_WAITALL) != sizeof(float)) goto incomplete;
        if (recv(client_fd, &ack_time[i], sizeof(float), MSG_WAITALL) != sizeof(float)) goto incomplete;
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

    close(client_fd);
    close(server_fd);
    return 0;
incomplete:
    fprintf(stderr, "Incomplete or invalid simulation results.\n");
    close(client_fd);
    close(server_fd);
    return 1;
}
