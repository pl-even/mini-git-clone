// sha1.h


#ifndef SHA1_H
#define SHA1_H
// #pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

class SHA1 {
public:
    // Computes the SHA-1 hash of input and returns it as a 40-char hex string.
    static std::string hash(const std::string& input) {
        uint32_t h0 = 0x67452301;
        uint32_t h1 = 0xEFCDAB89;
        uint32_t h2 = 0x98BADCFE;
        uint32_t h3 = 0x10325476;
        uint32_t h4 = 0xC3D2E1F0;

        std::vector<uint8_t> msg(input.begin(), input.end());
        uint64_t bitLength = static_cast<uint64_t>(msg.size()) * 8;

        // Padding.
        msg.push_back(0x80);
        while (msg.size() % 64 != 56) {
            msg.push_back(0x00);
        }
        for (int i = 7; i >= 0; --i) {
            msg.push_back(static_cast<uint8_t>((bitLength >> (i * 8)) & 0xFF));
        }

        // Process each 512-bit (64-byte) chunk.
        for (size_t chunkStart = 0; chunkStart < msg.size(); chunkStart += 64) {
            uint32_t w[80];

            // Break chunk into sixteen 32-bit big endian words.
            for (int i = 0; i < 16; ++i) {
                w[i] = (msg[chunkStart + i * 4] << 24) |
                       (msg[chunkStart + i * 4 + 1] << 16) |
                       (msg[chunkStart + i * 4 + 2] << 8) |
                       (msg[chunkStart + i * 4 + 3]);
            }

            // Extend to 80 words. Each new word is derived from earlier ones
            // via XOR and a left rotate - this "mixes" the data thoroughly.
            for (int i = 16; i < 80; ++i) {
                uint32_t val = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
                w[i] = leftRotate(val, 1);
            }

            uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;

            // The 80-round main loop. Four stages of 20 rounds each, each
            // stage using a different mixing function and constant
            for (int i = 0; i < 80; ++i) {
                uint32_t f, k;
                if (i < 20) {
                    f = (b & c) | ((~b) & d);
                    k = 0x5A827999;
                } else if (i < 40) {
                    f = b ^ c ^ d;
                    k = 0x6ED9EBA1;
                } else if (i < 60) {
                    f = (b & c) | (b & d) | (c & d);
                    k = 0x8F1BBCDC;
                } else {
                    f = b ^ c ^ d;
                    k = 0xCA62C1D6;
                }

                uint32_t temp = leftRotate(a, 5) + f + e + k + w[i];
                e = d;
                d = c;
                c = leftRotate(b, 30);
                b = a;
                a = temp;
            }

            // Add this chunk's result into the running totals
            h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
        }

        // Produce final hash as 40 hex characters (20 bytes).
        std::ostringstream result;
        result << std::hex << std::setfill('0');
        result << std::setw(8) << h0;
        result << std::setw(8) << h1;
        result << std::setw(8) << h2;
        result << std::setw(8) << h3;
        result << std::setw(8) << h4;
        return result.str();
    }

private:
    static uint32_t leftRotate(uint32_t value, int bits) {
        return (value << bits) | (value >> (32 - bits));
    }
};

#endif 