#include <stdio.h>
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
    char text[] = "123456789";
    uint32_t crc = 0xFFFFFFFFu;            // standard starting value

    for (int i = 0; text[i] != '\0'; i++) {
        crc = crc32_add(crc, text[i]);
    }
    crc ^= 0xFFFFFFFFu;                    // standard final step

    printf("CRC-32: %08X\n", (unsigned int)crc);
    return 0;
}