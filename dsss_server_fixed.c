#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9999

typedef struct {
    int frequency;
    char spread[10000];
} Packet;

int main()
{
    const char key[] = "10110111000";
    char despread[10000], original[100];
    Packet p = {0};

    int n = strlen(key);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("Socket failed"); return 1; }
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0)
    {
        perror("Bind failed");
        close(sock);
        return 1;
    }
    printf("Server waiting...\n");

    // Receive entire spread data
    if (recvfrom(sock, &p, sizeof(p), 0, NULL, NULL) != sizeof(p))
    {
        printf("Incomplete packet.\n");
        close(sock);
        return 1;
    }
    p.spread[sizeof(p.spread) - 1] = '\0';
    int len = strlen(p.spread);
    if (len == 0 || len % n != 0 || len / n >= (int)sizeof(original) ||
        strspn(p.spread, "01") != (size_t)len)
    {
        printf("Invalid spread data or key length.\n");
        close(sock);
        return 1;
    }
    printf("\nReceived data : %s\n", p.spread);
    printf("Frequency     : %d Hz\n", p.frequency);

    // XOR spread data with repeating key
    for (int i = 0; i < len; i++)
        despread[i] = (p.spread[i] == key[i % n]) ? '0' : '1';
    despread[len] = '\0';

    // Recover one bit from each group
    int k = 0;
    for (int i = 0; i < len; i += n)
        original[k++] = despread[i];
    original[k] = '\0';

    printf("Despread data : %s\n", despread);
    printf("Recovered data: %s\n", original);
    close(sock);
    return 0;
}
