#include <opencad/core/Ids.h>

#include <random>
#include <stdexcept>

#if OPENCAD_HAS_BOOST
  #include <boost/uuid/random_generator.hpp>
  #include <boost/uuid/uuid.hpp>
#endif

namespace opencad::core {

static std::uint8_t hexNibble(char c)
{
    if (c >= '0' && c <= '9') return static_cast<std::uint8_t>(c - '0');
    if (c >= 'a' && c <= 'f') return static_cast<std::uint8_t>(10 + (c - 'a'));
    if (c >= 'A' && c <= 'F') return static_cast<std::uint8_t>(10 + (c - 'A'));
    throw std::invalid_argument("ObjectId hex parse error");
}

std::size_t ObjectIdHash::operator()(const ObjectId& id) const noexcept
{
    // FNV-1a over 16 bytes
    std::size_t h = 1469598103934665603ull;
    for (auto b : id.bytes) {
        h ^= static_cast<std::size_t>(b);
        h *= 1099511628211ull;
    }
    return h;
}

ObjectId newObjectId()
{
#if OPENCAD_HAS_BOOST
    // Use Boost UUID v4 generator when available.
    static thread_local boost::uuids::random_generator gen;
    const boost::uuids::uuid u = gen();

    ObjectId id;
    static_assert(sizeof(u.data) == 16);
    for (std::size_t i = 0; i < 16; ++i)
        id.bytes[i] = u.data[i];
    return id;
#else
    // Fallback: UUIDv4-ish bytes from a thread-local PRNG.
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    ObjectId id;
    for (std::size_t i = 0; i < id.bytes.size(); ++i)
        id.bytes[i] = static_cast<std::uint8_t>(rng() & 0xFFu);

    // Set UUIDv4-ish bits (not fully RFC4122, but stable formatting)
    id.bytes[6] = (id.bytes[6] & 0x0Fu) | 0x40u;
    id.bytes[8] = (id.bytes[8] & 0x3Fu) | 0x80u;
    return id;
#endif
}

std::string toString(const ObjectId& id)
{
    static constexpr char kHex[] = "0123456789abcdef";
    std::string s;
    s.resize(32);
    for (std::size_t i = 0; i < 16; ++i) {
        const auto b = id.bytes[i];
        s[2 * i + 0] = kHex[(b >> 4) & 0x0F];
        s[2 * i + 1] = kHex[b & 0x0F];
    }
    return s;
}

ObjectId fromString(std::string_view hex32)
{
    if (hex32.size() != 32)
        throw std::invalid_argument("ObjectId must be 32 hex chars");

    ObjectId id;
    for (std::size_t i = 0; i < 16; ++i) {
        const auto hi = hexNibble(hex32[2 * i + 0]);
        const auto lo = hexNibble(hex32[2 * i + 1]);
        id.bytes[i] = static_cast<std::uint8_t>((hi << 4) | lo);
    }
    return id;
}

} // namespace opencad::core
