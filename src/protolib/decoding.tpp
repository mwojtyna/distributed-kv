#ifndef DECODING_TPP
#define DECODING_TPP

#include "decoding.hpp"

#include <cstdint>
#include <expected>
#include <type_traits>
#include <vector>

namespace protolib {
template <size_t LengthFieldSize>
    requires(LengthFieldSize >= 1 and LengthFieldSize <= 8)
std::expected<std::vector<uint8_t>, PacketDecoder::DecodingError>
PacketDecoder::read_variable_length_bytes() {
    if (m_Buf.size() - m_Cursor < LengthFieldSize) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    // LoL
    using length_field_t = std::conditional_t<
        LengthFieldSize <= 1, uint8_t,
        std::conditional_t<LengthFieldSize <= 2, uint16_t,
                           std::conditional_t<LengthFieldSize <= 4, uint32_t, uint64_t>>>;

    length_field_t fieldSize = 0;
    if constexpr (LengthFieldSize == 1) {
        fieldSize = m_Buf[m_Cursor];
    } else {
        for (size_t i = 0; i < LengthFieldSize; ++i) {
            fieldSize = static_cast<length_field_t>(
                (fieldSize << 8) | static_cast<length_field_t>(m_Buf[m_Cursor + i]));
        }
    }

    const size_t dataStart = m_Cursor + LengthFieldSize;
    if (m_Buf.size() - dataStart < fieldSize) {
        return std::unexpected(DecodingError::OutOfRange);
    }

    const auto begin = m_Buf.begin() + static_cast<ptrdiff_t>(dataStart);
    const auto end = begin + static_cast<ptrdiff_t>(fieldSize);
    std::vector<uint8_t> out(begin, end);

    m_Cursor = dataStart + static_cast<size_t>(fieldSize);
    return out;
}
} // namespace protolib

#endif // DECODING_TPP
