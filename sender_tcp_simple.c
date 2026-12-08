#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9020
#define CHUNK_SIZE 1024

// Send all bytes, even if send() sends only part of them.
int send_all(int sock, const void *data, size_t len)
{
    const char *p = data;
    while (len > 0) {
        ssize_t n = send(sock, p, len, 0);
        if (n <= 0) return -1;
        p += n;
        len -= n;
    }
    return 0;
}

int main(void)
{
    char path[1024], filename[256] = {0}, buffer[CHUNK_SIZE];
    char ack;
    int sock = -1, result = 1;
    signal(SIGPIPE, SIG_IGN);

    printf("Enter full file path: ");
    if (!fgets(path, sizeof(path), stdin)) return 1;
    path[strcspn(path, "\r\n")] = '\0';

    FILE *fp = fopen(path, "rb");
    if (!fp) { perror("fopen"); return 1; }

    // Find file size, then return to the beginning.
    if (fseeko(fp, 0, SEEK_END) != 0) goto cleanup;
    off_t size = ftello(fp);
    if (size < 0 || fseeko(fp, 0, SEEK_SET) != 0) goto cleanup;
    uint64_t total = (uint64_t)size;

    // Extract only the filename from the path.
    char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    if (!*name || strlen(name) >= sizeof(filename)) goto cleanup;
    strcpy(filename, name);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) goto cleanup;
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        goto cleanup;

    // Send fixed-size filename and file size.
    if (send_all(sock, filename, sizeof(filename)) < 0 ||
        send_all(sock, &total, sizeof(total)) < 0) goto cleanup;

    uint64_t sent = 0;
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        if (send_all(sock, buffer, n) < 0) goto cleanup;
        sent += n;
        printf("\rSent: %llu / %llu bytes", (unsigned long long)sent,
               (unsigned long long)total);
        fflush(stdout);
    }
    if (ferror(fp) || sent != total) goto cleanup;
    if (shutdown(sock, SHUT_WR) < 0) goto cleanup;

    // Wait for confirmation that the receiver saved the file.
    if (recv(sock, &ack, 1, 0) == 1 && ack == 'Y') {
        printf("\nReceiver confirmed successful file saving.\n");
        result = 0;
    }

cleanup:
    if (result) fprintf(stderr, "\nTransfer failed or not confirmed.\n");
    fclose(fp);
    if (sock >= 0) close(sock);
    return result;
}
