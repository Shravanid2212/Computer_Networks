/*
 * bitstuffing.c
 * FLAG BITS WITH BIT STUFFING - Sender/Receiver simulation
 *
 * Input: any binary string, one per frame.
 * FLAG_BITS ("01111110") marks frame boundaries. To stop this exact
 * 6-consecutive-1s pattern ever appearing naturally inside the data, a
 * '0' is inserted after every 5 consecutive 1s in the data (stuffing).
 *
 * Correct case : every frame is properly stuffed before sending. The
 *                receiver destuffs each frame and recovers the exact
 *                original bits.
 * Error case   : stuffing is deliberately skipped for one chosen frame
 *                (simulating a sender bug). If that frame's data
 *                contains the literal FLAG_BITS pattern, the receiver's
 *                boundary search finds it "early" and cuts the frame
 *                short there -- the remaining bits are lost / misread
 *                as a separate frame.
 *
 * Compile: gcc bitstuffing.c -o bitstuffing
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FRAMES 20
#define MAX_LEN    100
#define MAX_STREAM 4096

#define FLAG_BITS "01111110"

/* ---------------------------------------------------------------------
 * stuffFrame
 * Inserts a '0' after every 5 consecutive '1' bits in the data, so the
 * 6-consecutive-1s FLAG pattern can never occur naturally in the body.
 * ------------------------------------------------------------------- */
int stuffFrame(const char *bits, char *out)
{
    int j = 0, ones = 0;
    for (int i = 0; bits[i]; i++)
    {
        out[j++] = bits[i];
        if (bits[i] == '1')
        {
            ones++;
            if (ones == 5) { out[j++] = '0'; ones = 0; }
        }
        else
        {
            ones = 0;
        }
    }
    out[j] = '\0';
    return j;
}

/* ---------------------------------------------------------------------
 * destuffFrame
 * Reverses stuffing: after every 5 consecutive 1s encountered while
 * scanning, the following bit is a stuffed '0' -- skip it.
 * ------------------------------------------------------------------- */
int destuffFrame(const char *stuffed, int len, char *out)
{
    int j = 0, ones = 0;
    for (int i = 0; i < len; i++)
    {
        out[j++] = stuffed[i];
        if (stuffed[i] == '1')
        {
            ones++;
            if (ones == 5) { i++; ones = 0; }   /* skip stuffed 0 */
        }
        else
        {
            ones = 0;
        }
    }
    out[j] = '\0';
    return j;
}

int main(void)
{
    int choice;

    while (1)
    {
        printf("\n===== BIT STUFFING FRAMING SIMULATOR =====\n");
        printf("FLAG pattern = %s\n", FLAG_BITS);
        printf("1. Correct Transmission (Sender -> Receiver)\n");
        printf("2. Error Case (Unstuffed FLAG pattern causes data loss)\n");
        printf("3. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) { printf("Invalid input.\n"); break; }
        if (choice == 3) { printf("Exiting.\n"); break; }
        if (choice != 1 && choice != 2) { printf("Invalid choice.\n"); continue; }

        int numFrames;
        printf("Enter number of frames: ");
        scanf("%d", &numFrames);
        if (numFrames <= 0 || numFrames > MAX_FRAMES)
        {
            printf("Invalid frame count (1-%d allowed).\n", MAX_FRAMES);
            continue;
        }

        char data[MAX_FRAMES][MAX_LEN];
        for (int i = 0; i < numFrames; i++)
        {
            printf("Enter binary data for frame %d (try 5+ consecutive 1s to test stuffing): ", i + 1);
            scanf("%s", data[i]);
        }

        int errorFrame = -1;
        if (choice == 2)
        {
            printf("Which frame should skip stuffing (simulate bug) (1-%d)? ", numFrames);
            scanf("%d", &errorFrame);
            if (errorFrame < 1 || errorFrame > numFrames)
            {
                printf("Invalid frame index.\n");
                continue;
            }
        }

        char stream[MAX_STREAM];
        int pos = 0;
        char received[MAX_FRAMES][MAX_LEN * 2];
        int numReceived = 0;

        printf("\n--- Sender Side ---\n");
        for (int i = 0; i < numFrames; i++)
        {
            char stuffed[MAX_LEN * 2];
            int slen;

            if (choice == 2 && (i + 1) == errorFrame)
            {
                /* BUG SIMULATION: send data completely unstuffed */
                strcpy(stuffed, data[i]);
                slen = (int) strlen(stuffed);
                printf("Frame %d : original = %s | STUFFING SKIPPED (bug) -> raw = %s\n",
                       i + 1, data[i], stuffed);
            }
            else
            {
                slen = stuffFrame(data[i], stuffed);
                printf("Frame %d : original = %s | stuffed = %s\n", i + 1, data[i], stuffed);
            }

            memcpy(stream + pos, FLAG_BITS, 8); pos += 8;
            memcpy(stream + pos, stuffed, (size_t) slen); pos += slen;
            memcpy(stream + pos, FLAG_BITS, 8); pos += 8;
        }
        stream[pos] = '\0';

        printf("\nFull transmitted bit stream: %s\n", stream);

        /* ---- Receiver: parse the stream using FLAG_BITS as delimiter ---- */
        printf("\n--- Receiver Side ---\n");
        int i = 0, frameNum = 1;

        while (i <= pos - 8)
        {
            if (strncmp(stream + i, FLAG_BITS, 8) != 0) { i++; continue; }
            i += 8;                      /* skip opening flag */
            int start = i;
            while (i <= pos - 8 && strncmp(stream + i, FLAG_BITS, 8) != 0) i++;
            int len = i - start;

            if (len > 0)
            {
                destuffFrame(stream + start, len, received[numReceived]);
                printf("Frame %d received: %s\n", frameNum, received[numReceived]);
                frameNum++;
                numReceived++;
            }

            if (i <= pos - 8 && strncmp(stream + i, FLAG_BITS, 8) == 0) i += 8; /* skip closing flag */
        }

        if (choice == 2)
        {
            int mismatch = (numReceived != numFrames);
            if (!mismatch)
            {
                for (int k = 0; k < numFrames; k++)
                    if (strcmp(received[k], data[k]) != 0) { mismatch = 1; break; }
            }

            if (mismatch)
            {
                printf("\n[ERROR DETECTED] Received data does not match what was sent!\n");
                printf("This happened because an unstuffed FLAG pattern inside Frame %d's data\n", errorFrame);
                printf("was mistaken for a frame boundary, causing that frame's data to be\n");
                printf("split apart and partially lost/misread as separate frames.\n");
                printf("Sender frame count: %d | Receiver frame count: %d\n", numFrames, numReceived);
            }
        }
    }

    return 0;
}
