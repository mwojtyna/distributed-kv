#include "decoding.hpp"

namespace protolib {
PacketDecoder::PacketDecoder(const std::vector<uint8_t>& p_Buf) : m_Buf(p_Buf) {}

std::expected<uint8_t, PacketDecoder::DecodingError> PacketDecoder::read_u8() {
    if (m_Cursor >= m_Buf.size()) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    return m_Buf[m_Cursor++];
}

std::expected<uint16_t, PacketDecoder::DecodingError> PacketDecoder::read_u16() {
    if (m_Buf.size() - m_Cursor < 2) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    const uint16_t out =
        (static_cast<uint16_t>(m_Buf[m_Cursor]) << 8) | static_cast<uint16_t>(m_Buf[m_Cursor + 1]);
    m_Cursor += 2;
    return out;
}

std::expected<uint64_t, PacketDecoder::DecodingError> PacketDecoder::read_u64() {
    if (m_Buf.size() - m_Cursor < 8) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    uint64_t out = 0;
    for (uint8_t i = 0; i < 8; i++) {
        out = (out << 8) | static_cast<uint64_t>(m_Buf[m_Cursor + i]);
    }
    m_Cursor += 8;

    return out;
}

std::expected<boost::uuids::uuid, PacketDecoder::DecodingError> PacketDecoder::read_uuid_v4() {
    constexpr uint8_t UUID_SIZE = 16;
    if (m_Buf.size() - m_Cursor < UUID_SIZE) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    uint8_t uuid_raw[UUID_SIZE];
    for (uint8_t i = 0; i < UUID_SIZE; i++) {
        uuid_raw[i] = m_Buf[m_Cursor + i];
    }
    m_Cursor += UUID_SIZE;

    return boost::uuids::uuid(uuid_raw);
}
} // namespace protolib