#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define MAX_ROW_SIZE 4096

// Read little-endian fields without assuming alignment or host byte order.
static uint32_t read_u32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static unsigned int read_u16(const unsigned char *p) {
    return p[0] | ((unsigned int)p[1] << 8);
}

int main(void) {
    FILE *inp = fopen("input.bmp", "rb");
    if (!inp) {
        printf("Couldn't open input.bmp\n");
        return 1;
    }

    unsigned char header[54];
    if (fread(header, 1, sizeof header, inp) != sizeof header ||
        header[0] != 'B' || header[1] != 'M' || read_u32(header + 14) < 40 ||
        read_u16(header + 26) != 1 || read_u16(header + 28) != 1 ||
        read_u32(header + 30) != 0) {
        fprintf(stderr, "Expected an uncompressed 1-bit Windows BMP.\n");
        fclose(inp);
        return 1;
    }

    unsigned int fileSize = read_u32(header + 2);
    unsigned int dataOffset = read_u32(header + 10);
    int32_t width = (int32_t)read_u32(header + 18);
    int32_t height = (int32_t)read_u32(header + 22);
    unsigned int bitsPerPixel = read_u16(header + 28);
    unsigned int imageSize = read_u32(header + 34);

    if (width <= 0 || width > MAX_ROW_SIZE * 8 || height == 0 ||
        height == INT32_MIN || dataOffset < 22ULL + read_u32(header + 14)) {
        fprintf(stderr, "Invalid dimensions or pixel offset.\n");
        fclose(inp);
        return 1;
    }

    // Each row is stored as a whole number of 32-bit blocks.
    int rowSize = ((width + 31) / 32) * 4;
    int realHeight = abs(height);
    uint64_t pixelBytes = (uint64_t)rowSize * realHeight;
    long available = fseek(inp, 0, SEEK_END) == 0 ? ftell(inp) : -1;
    if (dataOffset + pixelBytes > fileSize || available < 0 ||
        (uint64_t)available < fileSize) {
        fprintf(stderr, "Incomplete or unsupported bitmap size.\n");
        fclose(inp);
        return 1;
    }
    if (imageSize == 0) imageSize = (unsigned int)pixelBytes;

    FILE *out = fopen("output.txt", "w");
    if (!out) {
        fprintf(stderr, "Couldn't create output.txt.\n");
        fclose(inp);
        return 1;
    }
    unsigned char row[MAX_ROW_SIZE];
    int isTopDown = 0;
    if (height < 0) {
        isTopDown = 1;
    }

    for (int y = 0; y < realHeight; y++) {
        int rowIdx;
        if (isTopDown) {
            rowIdx = y;
        } else {
            rowIdx = realHeight - 1 - y;
        }
        long offset = (long)dataOffset + (long)rowIdx * rowSize;
        if (fseek(inp, offset, SEEK_SET) != 0 ||
            fread(row, 1, (size_t)rowSize, inp) != (size_t)rowSize) {
            fprintf(stderr, "Could not read row %d.\n", rowIdx);
            fclose(inp);
            fclose(out);
            return 1;
        }

        for (int x = 0; x < width; x++) {
            int byteIdx = x / 8;
            int bit = 7 - (x % 8);
            int pix = (row[byteIdx] >> bit) & 1;

            if (pix == 1) {
                printf("##");
                fprintf(out, "##");
            } else {
                printf("  ");
                fprintf(out, "  ");
            }
        }
        printf("\n");
        fprintf(out, "\n");
    }

    printf("\nWidth: %d\nHeight: %d\nBits per pixel: %u\nImage size: %u bytes\nFile size: %u bytes\n",
           width, realHeight, bitsPerPixel, imageSize, fileSize);
    fprintf(out, "\nWidth: %d\nHeight: %d\nBits per pixel: %u\nImage size: %u bytes\nFile size: %u bytes\n",
            width, realHeight, bitsPerPixel, imageSize, fileSize);

    fclose(inp);
    int writeFailed = ferror(out);
    if (fclose(out) != 0 || writeFailed) {
        fprintf(stderr, "Could not write output.txt.\n");
        return 1;
    }
    return 0;
}
