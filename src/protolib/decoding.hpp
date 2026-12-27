#ifndef DECODING_HPP
#define DECODING_HPP

#include <boost/uuid/uuid.hpp>

#include <cstdint>
#include <expected>
#include <vector>

namespace protolib {

/// Assumes network byte order (big endian).
class PacketDecoder {
public:
    enum class DecodingError {
        OutOfRange,
    };

    PacketDecoder(const std::vector<uint8_t>& p_Buf);

    std::expected<uint8_t, DecodingError> read_u8();
    std::expected<uint16_t, DecodingError> read_u16();
    std::expected<uint64_t, DecodingError> read_u64();

    /// Reads byte field of variable length. The length (in bytes) is specified in a
    /// separate field, before the variable bytes field.
    /// <br>Example: `Key Length` field, then `Key` field
    /// <br>LengthFieldSize - size in bytes of the length field (1..8)
    template <size_t LengthFieldSize>
        requires(LengthFieldSize >= 1 and LengthFieldSize <= 8)
    std::expected<std::vector<uint8_t>, DecodingError> read_variable_length_bytes();

    std::expected<boost::uuids::uuid, DecodingError> read_uuid_v4();

private:
    const std::vector<uint8_t>& m_Buf;
    size_t m_Cursor{0};
};

} // namespace protolib

#include "decoding.tpp"

#endif //DECODING_HPP
