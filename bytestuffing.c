/*
 * bytestuffing.c
 * FLAG BYTE WITH BYTE STUFFING - Sender/Receiver simulation
 *
 * Input: any string of characters/digits, one per frame.
 * FLAG marks frame boundaries. ESC is used to "escape" any FLAG or ESC
 * byte that legitimately appears inside the data, so the receiver never
 * mistakes it for a real boundary.
 *
 * Correct case : every frame is properly stuffed before sending. The
 *                receiver destuffs each frame and recovers the exact
 *                original data.
 * Error case   : stuffing is deliberately skipped for one chosen frame
 *                (simulating a sender bug). If that frame's data
 *                contains a literal FLAG character, the receiver's
 *                boundary search finds it "early" and cuts the frame
 *                short there -- the remaining data is lost / misread
 *                as a separate frame.
 *
 * Compile: gcc bytestuffing.c -o bytestuffing
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FRAMES 20
#define MAX_LEN    50
#define MAX_STREAM 2048

#define FLAG '$'
#define ESC  '#'

/* ---------------------------------------------------------------------
 * stuffFrame
 * Escapes every occurrence of FLAG or ESC inside the data by inserting
 * an ESC character right before it. Returns the stuffed length.
 * ------------------------------------------------------------------- */
int stuffFrame(const char *data, char *out)
{
    int j = 0;
    for (int i = 0; data[i]; i++)
    {
        if (data[i] == FLAG || data[i] == ESC)
            out[j++] = ESC;
        out[j++] = data[i];
    }
    out[j] = '\0';
    return j;
}

/* ---------------------------------------------------------------------
 * destuffFrame
 * Reverses stuffing: whenever an ESC is seen, skip it and take the next
 * character literally (undoing the escape). Returns recovered length.
 * ------------------------------------------------------------------- */
int destuffFrame(const char *stuffed, int len, char *out)
{
    int j = 0;
    for (int i = 0; i < len; i++)
    {
        if (stuffed[i] == ESC)
        {
            i++;                       /* skip the escape itself */
            if (i < len) out[j++] = stuffed[i];
        }
        else
        {
            out[j++] = stuffed[i];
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
        printf("\n===== BYTE STUFFING FRAMING SIMULATOR =====\n");
        printf("FLAG = '%c'   ESC = '%c'\n", FLAG, ESC);
        printf("1. Correct Transmission (Sender -> Receiver)\n");
        printf("2. Error Case (Unescaped FLAG causes data loss)\n");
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
            printf("Enter data for frame %d (chars/digits, include '%c' or '%c' to test stuffing): ",
                   i + 1, FLAG, ESC);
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
                /* BUG SIMULATION: send data completely unescaped */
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

            stream[pos++] = FLAG;
            memcpy(stream + pos, stuffed, (size_t) slen);
            pos += slen;
            stream[pos++] = FLAG;
        }
        stream[pos] = '\0';

        printf("\nFull transmitted stream: %s\n", stream);

        /* ---- Receiver: parse the stream using FLAG as the delimiter ---- */
        printf("\n--- Receiver Side ---\n");
        int i = 0;
        int frameNum = 1;

        while (i < pos)
        {
            if (stream[i] != FLAG) { i++; continue; }
            i++;                        /* skip opening flag */
            int start = i;
            while (i < pos)
            {
                if (stream[i] == ESC) { i += 2; continue; }  /* skip escaped byte, it's data */
                if (stream[i] == FLAG) break;                /* real closing flag found */
                i++;
            }
            int len = i - start;

            if (len > 0)
            {
                destuffFrame(stream + start, len, received[numReceived]);
                printf("Frame %d received: %s\n", frameNum, received[numReceived]);
                frameNum++;
                numReceived++;
            }

            if (i < pos && stream[i] == FLAG) i++;   /* skip closing flag */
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
                printf("This happened because an unescaped FLAG byte inside Frame %d's data\n", errorFrame);
                printf("was mistaken for a frame boundary, causing that frame's data to be\n");
                printf("split apart and partially lost/misread as separate frames.\n");
                printf("Sender frame count: %d | Receiver frame count: %d\n", numFrames, numReceived);
            }
        }
    }

    return 0;
}
