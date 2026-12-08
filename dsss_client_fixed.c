#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9999
#define FREQUENCY 500

typedef struct {
    int frequency;
    char spread[10000];
} Packet;

int main()
{
    char data[100];
    const char key[] = "10110111000";
    char expanded[10000];
    Packet p = {0};

    printf("Enter binary data: ");
    if (scanf("%99s", data) != 1) return 1;
    p.frequency = FREQUENCY;

    int n = strlen(key);
    int k = 0;

    if (strspn(data, "01") != strlen(data))
    {
        printf("Invalid binary input.\n");
        return 1;
    }

    // Expand each data bit and XOR with key
    for (int i = 0; data[i] != '\0'; i++)
    {
        for (int j = 0; j < n; j++)
        {
            expanded[k] = data[i];
            p.spread[k] = (data[i] == key[j]) ? '0' : '1';
            k++;
        }
    }
    expanded[k] = '\0';
    p.spread[k] = '\0';

    printf("\nOriginal data : %s\n", data);
    printf("Key code      : %s\n", key);
    printf("Key length    : %d\n", n);
    printf("Expanded data : %s\n", expanded);
    printf("Spread data   : %s\n", p.spread);
    printf("Frequency     : %d Hz\n", p.frequency);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("Socket failed"); return 1; }
    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    // Send entire spread data at once
    if (sendto(sock, &p, sizeof(p), 0,
               (struct sockaddr*)&server, sizeof(server)) != sizeof(p))
    {
        perror("Send failed");
        close(sock);
        return 1;
    }
    printf("\nSpread data sent successfully.\n");
    close(sock);
    return 0;
}
