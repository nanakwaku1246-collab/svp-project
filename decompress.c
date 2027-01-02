#include <stdio.h>
#include <string.h>
#include <stdint.h>

uint32_t crc32_add(uint32_t crc, unsigned char byte) {
    crc ^= byte;
    for (int i = 0; i < 8; i++) {
        if (crc & 1) {
            crc = (crc >> 1) ^ 0xEDB88320u;
        } else {
            crc >>= 1;
        }
    }
    return crc;
}

int main(void) {
    FILE *in = fopen("output.huf", "rb");
    if (in == NULL) {
        printf("Could not open output.huf\n");
        return 1;
    }

    // 1. check the name tag
    char tag[4];
    if (fread(tag, 1, 4, in) != 4 || memcmp(tag, "HUF2", 4) != 0) {
        printf("This is not a HUF2 file\n");
        fclose(in);
        return 1;
    }

    // 2. read the original size (8 bytes, smallest first)
    unsigned long long total_bytes = 0;
    for (int i = 0; i < 8; i++) {
        int c = fgetc(in);
        if (c == EOF) {
            printf("File is cut short\n");
            fclose(in);
            return 1;
        }
        total_bytes |= (unsigned long long)c << (8 * i);
    }

    // read the stored CRC (4 bytes)
    uint32_t stored_crc = 0;
    for (int i = 0; i < 4; i++) {
        int c = fgetc(in);
        if (c == EOF) {
            printf("File is cut short\n");
            fclose(in);
            return 1;
        }
        stored_crc |= (uint32_t)c << (8 * i);
    }

    // 3. read the 256 code lengths
    int length[256];
    for (int i = 0; i < 256; i++) {
        length[i] = fgetc(in);
        if (length[i] == EOF || length[i] > 64) {
            printf("Bad header\n");
            fclose(in);
            return 1;
        }
    }

    // 4. list the symbols in canonical order and count each length
    int count[65] = {0};
    int symbols[256];
    int n = 0;
    for (int len = 1; len <= 64; len++) {
        for (int s = 0; s < 256; s++) {
            if (length[s] == len) {
                symbols[n++] = s;
                count[len]++;
            }
        }
    }

    FILE *out = fopen("restored.txt", "wb");
    if (out == NULL) {
        printf("Could not create restored.txt\n");
        fclose(in);
        return 1;
    }

    // 5. read one bit at a time until a code matches
    int byte = 0;
    int left = 0;                  // unread bits in the current byte
    uint32_t crc = 0xFFFFFFFFu;

    for (unsigned long long done = 0; done < total_bytes; done++) {
        unsigned long long code = 0;
        unsigned long long first = 0;   // first code of this length
        int index = 0;                  // its place in symbols[]
        int found = 0;

        for (int len = 1; len <= 64 && !found; len++) {
            if (left == 0) {
                byte = fgetc(in);
                if (byte == EOF) {
                    break;
                }
                left = 8;
            }
            left--;
            code |= (byte >> left) & 1;

            if (code >= first && code - first < (unsigned long long)count[len]) {
                int s = symbols[index + (int)(code - first)];
                fputc(s, out);
                crc = crc32_add(crc, s);
                found = 1;
            }
            index += count[len];
            first = (first + count[len]) << 1;
            code <<= 1;
        }

        if (!found) {
            printf("File is damaged or cut short\n");
            fclose(in);
            fclose(out);
            remove("restored.txt");
            return 1;
        }
    }

    crc ^= 0xFFFFFFFFu;
    int failed = ferror(out);
    fclose(in);
    if (fclose(out) != 0 || failed || crc != stored_crc) {
        printf("Restore failed: CRC mismatch or write error\n");
        remove("restored.txt");
        return 1;
    }
    printf("Restored %llu bytes to restored.txt\n", total_bytes);
    return 0;
}