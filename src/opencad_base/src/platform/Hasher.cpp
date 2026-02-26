#include <opencad/base/platform/DefaultServices.h>
#include <opencad/base/platform/IHasher.h>

#include <opencad/base/crypto/Sha256.h>

#include <array>
#include <cstdint>
#include <memory>

#if OPENCAD_HAS_BOOST
  #include <boost/uuid/detail/sha1.hpp>
#endif

namespace opencad::base::platform {

static std::string toLowerHex(const std::uint8_t* bytes, std::size_t n)
{
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.resize(n * 2);
    for (std::size_t i = 0; i < n; ++i) {
        out[i * 2 + 0] = kHex[(bytes[i] >> 4) & 0x0F];
        out[i * 2 + 1] = kHex[bytes[i] & 0x0F];
    }
    return out;
}

#if OPENCAD_HAS_BOOST
class BoostSha1Hasher final : public IHasher {
public:
    std::string algorithmId() const override { return "sha1"; }

    std::string hex(std::string_view bytes) const override
    {
        boost::uuids::detail::sha1 s;
        s.process_bytes(bytes.data(), bytes.size());

        unsigned int digest[5] = {0, 0, 0, 0, 0};
        s.get_digest(digest);

        // SHA1 digest is 20 bytes, digest[] are 32-bit words in host order.
        std::array<std::uint8_t, 20> raw{};
        for (int i = 0; i < 5; ++i) {
            const std::uint32_t w = static_cast<std::uint32_t>(digest[i]);
            raw[i * 4 + 0] = static_cast<std::uint8_t>((w >> 24) & 0xFF);
            raw[i * 4 + 1] = static_cast<std::uint8_t>((w >> 16) & 0xFF);
            raw[i * 4 + 2] = static_cast<std::uint8_t>((w >> 8) & 0xFF);
            raw[i * 4 + 3] = static_cast<std::uint8_t>(w & 0xFF);
        }
        return toLowerHex(raw.data(), raw.size());
    }
};
#endif

class Sha256Hasher final : public IHasher {
public:
    std::string algorithmId() const override { return "sha256"; }
    std::string hex(std::string_view bytes) const override { return opencad::base::crypto::sha256Hex(bytes); }
};

std::shared_ptr<IHasher> makeDefaultHasher()
{
#if OPENCAD_HAS_BOOST
    return std::make_shared<BoostSha1Hasher>();
#else
    return std::make_shared<Sha256Hasher>();
#endif
}

} // namespace opencad::base::platform
