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

struct Node {
    unsigned char symbol;
    int count;
    int left, right;       // -1 means no child
};

void insert(struct Node heap[], int *size, struct Node item) {
    int i = *size;
    heap[i] = item;
    *size = *size + 1;

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (heap[i].count >= heap[parent].count) {
            break;
        }
        struct Node temp = heap[i];
        heap[i] = heap[parent];
        heap[parent] = temp;
        i = parent;
    }
}

struct Node remove_min(struct Node heap[], int *size) {
    struct Node smallest = heap[0];
    *size = *size - 1;
    heap[0] = heap[*size];

    int i = 0;
    while (1) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int best = i;

        if (left < *size && heap[left].count < heap[best].count) {
            best = left;
        }
        if (right < *size && heap[right].count < heap[best].count) {
            best = right;
        }
        if (best == i) {
            break;
        }
        struct Node temp = heap[i];
        heap[i] = heap[best];
        heap[best] = temp;
        i = best;
    }
    return smallest;
}

void get_lengths(struct Node tree[], struct Node n, int length[], int depth) {
    if (n.left == -1) {
        length[n.symbol] = depth > 0 ? depth : 1;
        return;
    }
    get_lengths(tree, tree[n.left], length, depth + 1);
    get_lengths(tree, tree[n.right], length, depth + 1);
}

void make_codes(int length[], unsigned long long codes[]) {
    unsigned long long code = 0;

    for (int len = 1; len <= 64; len++) {
        for (int s = 0; s < 256; s++) {
            if (length[s] == len) {
                codes[s] = code;
                code++;
            }
        }
        code <<= 1;
    }
}

int main(void) {
    FILE *file = fopen("input.txt", "rb");
    if (file == NULL) {
        printf("Could not open input.txt\n");
        return 1;
    }

    // count the bytes
    int freq[256] = {0};
    unsigned long long total_bytes = 0;
    int c;
    uint32_t crc = 0xFFFFFFFFu;
    while ((c = fgetc(file)) != EOF) {
        freq[c]++;
        total_bytes++;
        crc = crc32_add(crc, c);
    }

    crc ^= 0xFFFFFFFFu;
    if (ferror(file)) {
        printf("Could not read input.txt\n");
        fclose(file);
        return 1;
    }

    // build the tree
    struct Node heap[256];
    struct Node tree[512];
    int size = 0;
    int used = 0;

    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            insert(heap, &size, (struct Node){i, freq[i], -1, -1});
        }
    }

    while (size > 1) {
        tree[used] = remove_min(heap, &size);
        tree[used + 1] = remove_min(heap, &size);
        int total = tree[used].count + tree[used + 1].count;
        insert(heap, &size, (struct Node){0, total, used, used + 1});
        used += 2;
    }

    int length[256] = {0};
    unsigned long long codes[256] = {0};
    if (size == 1) {                        // skipped for an empty file
        get_lengths(tree, heap[0], length, 0);
        make_codes(length, codes);
    }

    // write the header: name tag, original size, CRC, 256 code lengths
    FILE *out = fopen("output.huf", "wb");
    if (out == NULL) {
        printf("Could not create output.huf\n");
        fclose(file);
        return 1;
    }
    fputs("HUF2", out);
    for (int i = 0; i < 8; i++) {
        fputc((int)((total_bytes >> (8 * i)) & 0xFF), out);
    }
    for (int i = 0; i < 4; i++) {
        fputc((int)((crc >> (8 * i)) & 0xFF), out);
    }
    for (int i = 0; i < 256; i++) {
        fputc(length[i], out);
    }

    // read the input again and write each byte's code, bit by bit
    rewind(file);
    unsigned char byte = 0;
    int filled = 0;

    while ((c = fgetc(file)) != EOF) {
        for (int b = length[c] - 1; b >= 0; b--) {
            byte = (byte << 1) | ((codes[c] >> b) & 1);
            filled++;
            if (filled == 8) {
                fputc(byte, out);
                byte = 0;
                filled = 0;
            }
        }
    }
    if (filled > 0) {
        fputc(byte << (8 - filled), out);
    }

    long out_size = ftell(out);
    int failed = ferror(file) || ferror(out);
    fclose(file);
    if (fclose(out) != 0 || failed) {
        printf("Compression failed\n");
        remove("output.huf");
        return 1;
    }

    printf("Original:   %llu bytes\n", total_bytes);
    printf("Compressed: %ld bytes\n", out_size);
    return 0;
}
