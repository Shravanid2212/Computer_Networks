#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;

    int total;
    char hamming[23];

    socklen_t addr_size = sizeof(client_addr);

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    // Listen
    listen(server_fd, 5);

    printf("Server waiting for connection...\n");

    // Accept
    client_fd = accept(server_fd,
                       (struct sockaddr *)&client_addr,
                       &addr_size);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    // Receive total number of bits
    if (recv(client_fd, &total, sizeof(total), MSG_WAITALL) != sizeof(total) || total != 21)
    {
        printf("Invalid code length. Expected 21 bits.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    // Receive Hamming code
    if (recv(client_fd, hamming + 1, total, MSG_WAITALL) != total)
    {
        printf("Incomplete Hamming code.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    hamming[total + 1] = '\0';

    printf("\n----- HAMMING CODE RECEIVER -----\n");

    printf("Received Hamming Code: ");

    for (int pos = total; pos >= 1; pos--)
        printf("%c", hamming[pos]);

    printf("\n");

    int r = 5;

    int error_position = 0;

    /*
        Check P1, P2, P4, P8...
    */

    for (int p = 0; p < r; p++)
    {
        int parity_pos = 1 << p;
        int count = 0;

        for (int pos = 1; pos <= total; pos++)
        {
            if (pos & parity_pos)
            {
                if (hamming[pos] == '1')
                {
                    count++;
                }
            }
        }

        int parity_result;

        // Even parity
        if (count % 2 == 0)
            parity_result = 0;
        else
            parity_result = 1;

        printf("P%d check = %d\n",
               parity_pos,
               parity_result);

        /*
            If parity check is 1,
            this parity bit contributes to error position.
        */

        if (parity_result == 1)
        {
            error_position += parity_pos;
        }
    }

    printf("\n");

    if (error_position == 0)
    {
        printf("No error detected.\n");
    }
    else if (error_position <= total)
    {
        printf("Error detected at position: %d\n",
               error_position);

        // Correct the error
        if (hamming[error_position] == '0')
            hamming[error_position] = '1';
        else
            hamming[error_position] = '0';

        printf("Corrected Hamming Code: ");

        for (int pos = total; pos >= 1; pos--)
            printf("%c", hamming[pos]);

        printf("\n");
    }

    else
    {
        printf("Invalid error position; cannot correct.\n");
    }

    close(client_fd);
    close(server_fd);

    return 0;
}
