/*
 * bytecount.c
 * BYTE COUNT FRAMING - Sender/Receiver simulation, with checksum
 *
 * Frame format on the wire:  [count][data...][checksum]
 *   count    = number of data bytes that follow (1 byte)
 *   data     = the actual payload bytes
 *   checksum = sum of all data bytes, mod 256 (1 byte)
 *
 * Correct case : sender builds frames correctly, receiver parses them
 *                back perfectly and every checksum matches.
 * Error case   : one frame's COUNT byte is deliberately corrupted before
 *                transmission (the checksum byte is left untouched --
 *                it still holds the value computed from the ORIGINAL,
 *                correct data). Because the receiver now reads the
 *                wrong number of bytes as "data", the checksum it
 *                recomputes from those wrong bytes will not match the
 *                stored checksum -- so the error IS detected.
 *
 *                BUT: by the time the mismatch is noticed, the
 *                receiver's read cursor has already advanced to the
 *                wrong position. Detecting the corruption does NOT
 *                un-corrupt the frame boundaries -- every frame after
 *                the corrupted one can still be misread. This is the
 *                key lesson: a checksum gives you DETECTION, not
 *                automatic RECOVERY or resynchronization.
 *
 * Compile: gcc bytecount.c -o bytecount
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FRAMES     20
#define MAX_FRAME_LEN  50
#define MAX_STREAM     2048

typedef struct {
    char data[MAX_FRAME_LEN];
    int  len;
} Frame;

/* ---------------------------------------------------------------------
 * computeChecksum
 * Sums every data byte and reduces it to a single 0-255 value using
 * modulo 256. Both sender and receiver run this exact same function --
 * the receiver just runs it on whatever bytes it actually read, which
 * may or may not be the true original data.
 * ------------------------------------------------------------------- */
unsigned char computeChecksum(const char *data, int len)
{
    unsigned int sum = 0;
    for (int i = 0; i < len; i++)
        sum += (unsigned char) data[i];
    return (unsigned char) (sum % 256);
}

/* ---------------------------------------------------------------------
 * buildStream
 * Sender-side: converts an array of frames into one continuous raw byte
 * stream of the form  [count][data...][checksum][count][data...][checksum]...
 * The count and checksum bytes hold actual integer values (not ASCII
 * digits), matching how real byte-count framing works.
 * ------------------------------------------------------------------- */
int buildStream(Frame frames[], int numFrames, unsigned char stream[])
{
    int pos = 0;
    for (int i = 0; i < numFrames; i++)
    {
        stream[pos++] = (unsigned char) frames[i].len;        /* count byte */

        for (int j = 0; j < frames[i].len; j++)
            stream[pos++] = (unsigned char) frames[i].data[j];

        unsigned char chk = computeChecksum(frames[i].data, frames[i].len);
        stream[pos++] = chk;                                   /* checksum byte */
    }
    return pos;
}

/* ---------------------------------------------------------------------
 * printStream
 * Displays the raw byte stream as a list of numeric byte values, since
 * count/checksum bytes aren't printable characters.
 * ------------------------------------------------------------------- */
void printStream(unsigned char stream[], int len)
{
    printf("Raw stream (byte values): ");
    for (int i = 0; i < len; i++)
        printf("%d ", stream[i]);
    printf("\n");
}

/* ---------------------------------------------------------------------
 * receiveStream
 * Receiver-side: walks the raw stream using ONLY the byte-count framing
 * rule -- read one byte as the count, read that many following bytes as
 * data, read one more byte as the checksum, and verify it. If the count
 * was wrong, the receiver has no way to know until either it runs out
 * of bytes, or the checksum it recomputes fails to match.
 * ------------------------------------------------------------------- */
void receiveStream(unsigned char stream[], int len)
{
    int i = 0;
    int frameNum = 1;

    printf("\n--- Receiver Parsing ---\n");
    while (i < len)
    {
        int count = stream[i];
        i++;

        printf("Frame %d : count = %d -> data = ", frameNum, count);

        /* need `count` data bytes PLUS 1 checksum byte remaining */
        if (i + count + 1 > len)
        {
            printf("[ERROR: not enough bytes remaining - frame boundaries lost sync]\n");
            break;
        }

        char received[MAX_FRAME_LEN];
        for (int j = 0; j < count; j++)
        {
            received[j] = (char) stream[i + j];
            printf("%c", stream[i + j]);
        }
        received[count] = '\0';
        i += count;

        unsigned char storedChecksum   = stream[i];
        unsigned char computedChecksum = computeChecksum(received, count);
        i++;   /* move past the checksum byte */

        printf(" | checksum sent = %d, recomputed = %d", storedChecksum, computedChecksum);

        if (storedChecksum != computedChecksum)
            printf(" -> [CHECKSUM MISMATCH: frame corrupted!]\n");
        else
            printf(" -> OK\n");

        frameNum++;
    }
}

int main(void)
{
    int choice;

    while (1)
    {
        printf("\n===== BYTE COUNT FRAMING SIMULATOR (with checksum) =====\n");
        printf("1. Correct Transmission (Sender -> Receiver)\n");
        printf("2. Error Case (Corrupted Byte Count)\n");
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

        Frame frames[MAX_FRAMES];
        for (int i = 0; i < numFrames; i++)
        {
            printf("Enter data for frame %d: ", i + 1);
            scanf("%s", frames[i].data);
            frames[i].len = (int) strlen(frames[i].data);
        }

        unsigned char stream[MAX_STREAM];
        int streamLen = buildStream(frames, numFrames, stream);

        printf("\n--- Sender Side ---\n");
        for (int i = 0; i < numFrames; i++)
        {
            unsigned char chk = computeChecksum(frames[i].data, frames[i].len);
            printf("Frame %d : [count=%d] %s [checksum=%d]\n",
                   i + 1, frames[i].len, frames[i].data, chk);
        }
        printStream(stream, streamLen);

        if (choice == 2)
        {
            int frameIdx, wrongCount;
            printf("\nWhich frame's count do you want to corrupt (1-%d)? ", numFrames);
            scanf("%d", &frameIdx);
            printf("Enter the incorrect byte count value to inject: ");
            scanf("%d", &wrongCount);

            if (frameIdx < 1 || frameIdx > numFrames)
            {
                printf("Invalid frame index.\n");
                continue;
            }

            /* locate that frame's count-byte position in the stream.
             * Each earlier frame occupies (1 count byte + its data + 1 checksum byte). */
            int pos = 0;
            for (int i = 0; i < frameIdx - 1; i++)
                pos += 1 + frames[i].len + 1;

            printf("\n[Injecting error] Frame %d count changed from %d to %d\n",
                   frameIdx, stream[pos], wrongCount);
            printf("(Note: the checksum byte is NOT touched -- it still reflects\n");
            printf("the TRUE original data, which is exactly what will expose the error.)\n");
            stream[pos] = (unsigned char) wrongCount;

            printStream(stream, streamLen);
        }

        receiveStream(stream, streamLen);
    }

    return 0;
}