#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <queue>
#include <string>
#include <utility>
#include <vector>

using Bytes = std::vector<unsigned char>;
using Lengths = std::array<int, 256>;

uint32_t crc32(const Bytes& data) {
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char byte : data) {
        crc ^= byte;
        for (int i = 0; i < 8; i++)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
    }
    return crc ^ 0xFFFFFFFFu;
}

// Build the Huffman tree and return each byte's code length
Lengths codeLengths(const Bytes& data) {
    std::array<uint64_t, 256> freq{};
    for (unsigned char b : data) freq[b]++;

    using Item = std::pair<uint64_t, int>;          // count, node number
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
    std::vector<std::vector<int>> members;          // bytes under each node
    Lengths length{};

    for (int s = 0; s < 256; s++) {
        if (freq[s] > 0) {
            heap.push({freq[s], (int)members.size()});
            members.push_back({s});
        }
    }
    if (members.size() == 1) length[members[0][0]] = 1;

    while (heap.size() > 1) {
        Item a = heap.top(); heap.pop();
        Item b = heap.top(); heap.pop();
        std::vector<int> joined = members[a.second];
        joined.insert(joined.end(), members[b.second].begin(), members[b.second].end());
        for (int s : joined) length[s]++;           // one level deeper
        heap.push({a.first + b.first, (int)members.size()});
        members.push_back(joined);
    }
    return length;
}

// Symbols in canonical order: by length, then by byte value
std::vector<int> canonicalOrder(const Lengths& length) {
    std::vector<int> order;
    for (int len = 1; len <= 64; len++)
        for (int s = 0; s < 256; s++)
            if (length[s] == len) order.push_back(s);
    return order;
}

std::array<uint64_t, 256> makeCodes(const Lengths& length) {
    std::array<uint64_t, 256> codes{};
    uint64_t code = 0;
    int previous = 0;
    for (int s : canonicalOrder(length)) {
        code <<= (length[s] - previous);
        codes[s] = code++;
        previous = length[s];
    }
    return codes;
}

void putNumber(Bytes& out, uint64_t value, int bytes) {
    for (int i = 0; i < bytes; i++) out.push_back((value >> (8 * i)) & 0xFF);
}

uint64_t getNumber(const Bytes& in, size_t pos, int bytes) {
    uint64_t value = 0;
    for (int i = 0; i < bytes; i++) value |= (uint64_t)in[pos + i] << (8 * i);
    return value;
}

Bytes compress(const Bytes& data) {
    Lengths length = codeLengths(data);
    auto codes = makeCodes(length);

    Bytes out = {'H', 'U', 'F', '2'};
    putNumber(out, data.size(), 8);
    putNumber(out, crc32(data), 4);
    for (int len : length) out.push_back(len);

    unsigned char byte = 0;
    int filled = 0;
    for (unsigned char c : data) {
        for (int b = length[c] - 1; b >= 0; b--) {
            byte = (byte << 1) | ((codes[c] >> b) & 1);
            if (++filled == 8) {
                out.push_back(byte);
                byte = 0;
                filled = 0;
            }
        }
    }
    if (filled > 0) out.push_back(byte << (8 - filled));
    return out;
}

bool decompress(const Bytes& in, Bytes& out) {
    const size_t header = 4 + 8 + 4 + 256;
    if (in.size() < header || std::string(in.begin(), in.begin() + 4) != "HUF2")
        return false;

    uint64_t total = getNumber(in, 4, 8);
    uint32_t stored = (uint32_t)getNumber(in, 12, 4);
    Lengths length{};
    std::array<uint64_t, 65> count{};
    for (int i = 0; i < 256; i++) {
        length[i] = in[16 + i];
        if (length[i] > 64) return false;
        if (length[i] > 0) count[length[i]]++;
    }
    std::vector<int> order = canonicalOrder(length);

    size_t bit = header * 8;                        // next bit to read
    while (out.size() < total) {
        uint64_t code = 0, first = 0, index = 0;
        bool found = false;
        for (int len = 1; len <= 64 && !found; len++) {
            if (bit >= in.size() * 8) return false;
            code |= (in[bit / 8] >> (7 - bit % 8)) & 1;
            bit++;
            if (code >= first && code - first < count[len]) {
                out.push_back(order[index + (code - first)]);
                found = true;
            }
            index += count[len];
            first = (first + count[len]) << 1;
            code <<= 1;
        }
        if (!found) return false;
    }
    return crc32(out) == stored;
}

int main(int argc, char* argv[]) {
    std::string mode = argc == 4 ? argv[1] : "";
    if (mode != "c" && mode != "d") {
        std::cout << "Usage: huffcpp c|d input output\n";
        return 1;
    }

    std::ifstream file(argv[2], std::ios::binary);
    if (!file) {
        std::cout << "Could not open " << argv[2] << "\n";
        return 1;
    }
    Bytes input((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    Bytes output;
    if (mode == "c") {
        output = compress(input);
    } else if (!decompress(input, output)) {
        std::cout << "File is damaged or not a HUF2 file\n";
        return 1;
    }

    std::ofstream result(argv[3], std::ios::binary);
    result.write(reinterpret_cast<const char*>(output.data()), output.size());
    result.close();
    if (!result) {
        std::cout << "Could not write " << argv[3] << "\n";
        std::remove(argv[3]);
        return 1;
    }
    std::cout << input.size() << " bytes -> " << output.size() << " bytes\n";
    return 0;
}