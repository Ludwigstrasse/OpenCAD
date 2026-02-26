#include <opencad/base/crypto/Sha256.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace opencad::base::crypto {

static inline std::uint32_t rotr(std::uint32_t x, std::uint32_t n) { return (x >> n) | (x << (32u - n)); }

static inline std::uint32_t ch(std::uint32_t x, std::uint32_t y, std::uint32_t z) { return (x & y) ^ (~x & z); }
static inline std::uint32_t maj(std::uint32_t x, std::uint32_t y, std::uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }

static inline std::uint32_t bsig0(std::uint32_t x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); }
static inline std::uint32_t bsig1(std::uint32_t x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); }
static inline std::uint32_t ssig0(std::uint32_t x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); }
static inline std::uint32_t ssig1(std::uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

static const std::array<std::uint32_t, 64> K = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

static inline std::uint32_t loadBE32(const std::uint8_t* p)
{
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16)
         | (static_cast<std::uint32_t>(p[2]) << 8) | (static_cast<std::uint32_t>(p[3]));
}

static inline void storeBE32(std::uint8_t* p, std::uint32_t x)
{
    p[0] = static_cast<std::uint8_t>((x >> 24) & 0xFF);
    p[1] = static_cast<std::uint8_t>((x >> 16) & 0xFF);
    p[2] = static_cast<std::uint8_t>((x >> 8) & 0xFF);
    p[3] = static_cast<std::uint8_t>(x & 0xFF);
}

std::string sha256Hex(std::string_view bytes)
{
    // Preprocess
    const std::uint64_t bitLen = static_cast<std::uint64_t>(bytes.size()) * 8ull;
    std::vector<std::uint8_t> msg(bytes.begin(), bytes.end());
    msg.push_back(0x80);
    while ((msg.size() % 64) != 56)
        msg.push_back(0x00);
    for (int i = 7; i >= 0; --i)
        msg.push_back(static_cast<std::uint8_t>((bitLen >> (i * 8)) & 0xFF));

    // Initial hash
    std::uint32_t h0 = 0x6a09e667u;
    std::uint32_t h1 = 0xbb67ae85u;
    std::uint32_t h2 = 0x3c6ef372u;
    std::uint32_t h3 = 0xa54ff53au;
    std::uint32_t h4 = 0x510e527fu;
    std::uint32_t h5 = 0x9b05688cu;
    std::uint32_t h6 = 0x1f83d9abu;
    std::uint32_t h7 = 0x5be0cd19u;

    std::array<std::uint32_t, 64> w{};

    // Process blocks
    for (std::size_t off = 0; off < msg.size(); off += 64) {
        const std::uint8_t* block = msg.data() + off;

        for (int t = 0; t < 16; ++t)
            w[t] = loadBE32(block + t * 4);
        for (int t = 16; t < 64; ++t)
            w[t] = ssig1(w[t - 2]) + w[t - 7] + ssig0(w[t - 15]) + w[t - 16];

        std::uint32_t a = h0;
        std::uint32_t b = h1;
        std::uint32_t c = h2;
        std::uint32_t d = h3;
        std::uint32_t e = h4;
        std::uint32_t f = h5;
        std::uint32_t g = h6;
        std::uint32_t h = h7;

        for (int t = 0; t < 64; ++t) {
            const std::uint32_t t1 = h + bsig1(e) + ch(e, f, g) + K[t] + w[t];
            const std::uint32_t t2 = bsig0(a) + maj(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
        h5 += f;
        h6 += g;
        h7 += h;
    }

    std::array<std::uint8_t, 32> digest{};
    storeBE32(digest.data() + 0, h0);
    storeBE32(digest.data() + 4, h1);
    storeBE32(digest.data() + 8, h2);
    storeBE32(digest.data() + 12, h3);
    storeBE32(digest.data() + 16, h4);
    storeBE32(digest.data() + 20, h5);
    storeBE32(digest.data() + 24, h6);
    storeBE32(digest.data() + 28, h7);

    static const char* hex = "0123456789abcdef";
    std::string out;
    out.resize(64);
    for (std::size_t i = 0; i < digest.size(); ++i) {
        out[i * 2 + 0] = hex[(digest[i] >> 4) & 0xF];
        out[i * 2 + 1] = hex[digest[i] & 0xF];
    }
    return out;
}

} // namespace opencad::base::crypto
