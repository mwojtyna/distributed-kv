#include "decoding.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

using protolib::PacketDecoder;
using DecodingError = PacketDecoder::DecodingError;

// --- read_u8 ---

TEST(ReadU8Test, Success) {
    const std::vector<uint8_t> buf{0x00, 0x42, 0x7F, 0xFF};
    PacketDecoder decoder(buf);

    const auto r1 = decoder.read_u8();
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, 0x00);

    const auto r2 = decoder.read_u8();
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(*r2, 0x42);

    const auto r3 = decoder.read_u8();
    ASSERT_TRUE(r3.has_value());
    EXPECT_EQ(*r3, 0x7F);

    const auto r4 = decoder.read_u8();
    ASSERT_TRUE(r4.has_value());
    EXPECT_EQ(*r4, 0xFF);
}

TEST(ReadU8Test, EmptyBufferReturnsOutOfRange) {
    const std::vector<uint8_t> buf{};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_u8();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadU8Test, PastEndReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0xAB};
    PacketDecoder decoder(buf);

    ASSERT_TRUE(decoder.read_u8().has_value());

    const auto res = decoder.read_u8();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

// --- read_u16 ---

TEST(ReadU16Test, Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x12, 0x34, 0xFF, 0xFF};
    PacketDecoder decoder(buf);

    const auto r1 = decoder.read_u16();
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, uint16_t{0x0000});

    const auto r2 = decoder.read_u16();
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(*r2, uint16_t{0x1234});

    const auto r3 = decoder.read_u16();
    ASSERT_TRUE(r3.has_value());
    EXPECT_EQ(*r3, uint16_t{0xFFFF});
}

TEST(ReadU16Test, EmptyBufferReturnsOutOfRange) {
    const std::vector<uint8_t> buf{};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_u16();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadU16Test, InsufficientBytesReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0x12, 0x34, 0x56};
    PacketDecoder decoder(buf);

    ASSERT_TRUE(decoder.read_u16().has_value());

    const auto res = decoder.read_u16();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

// --- read_u64 ---

TEST(ReadU64Test, SuccessBigEndian) {
    // clang-format off
    const std::vector<uint8_t> buf{
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    };
    // clang-format on
    PacketDecoder decoder(buf);

    const auto r1 = decoder.read_u64();
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, uint64_t{0x0000000000000000});

    const auto r2 = decoder.read_u64();
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(*r2, uint64_t{0x0102030405060708});

    const auto r3 = decoder.read_u64();
    ASSERT_TRUE(r3.has_value());
    EXPECT_EQ(*r3, uint64_t{0xFFFFFFFFFFFFFFFF});
}

TEST(ReadU64Test, EmptyBufferReturnsOutOfRange) {
    const std::vector<uint8_t> buf{};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_u64();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadU64Test, InsufficientBytesReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_u64();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

// --- read_variable_length_bytes ---

TEST(ReadVariableLengthBytesTest, LengthFieldSize1Success) {
    const std::vector<uint8_t> buf{0x03, 'a', 'b', 'c'};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<1>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{'a', 'b', 'c'}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize2Success) {
    const std::vector<uint8_t> buf{0x00, 0x04, 0xDE, 0xAD, 0xBE, 0xEF};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<2>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0xDE, 0xAD, 0xBE, 0xEF}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize3Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x02, 0xAA, 0xBB};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<3>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0xAA, 0xBB}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize4Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x00, 0x02, 0x11, 0x22};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<4>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0x11, 0x22}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize5Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x00, 0x00, 0x02, 0x33, 0x44};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<5>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0x33, 0x44}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize6Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x55, 0x66};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<6>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0x55, 0x66}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize7Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x77, 0x88};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<7>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0x77, 0x88}));
}

TEST(ReadVariableLengthBytesTest, LengthFieldSize8Success) {
    const std::vector<uint8_t> buf{0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                   0x00, 0x03, 0x01, 0x02, 0x03};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<8>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, (std::vector<uint8_t>{0x01, 0x02, 0x03}));
}

TEST(ReadVariableLengthBytesTest, ZeroLengthAndSequentialRead) {
    const std::vector<uint8_t> buf{0x00, 0x02, 0xCA, 0xFE};
    PacketDecoder decoder(buf);

    const auto r1 = decoder.read_variable_length_bytes<1>();
    ASSERT_TRUE(r1.has_value());
    EXPECT_TRUE(r1->empty());

    const auto r2 = decoder.read_variable_length_bytes<1>();
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(*r2, (std::vector<uint8_t>{0xCA, 0xFE}));
}

TEST(ReadVariableLengthBytesTest, MultiByteLengthBigEndian) {
    // Length = 0x0102 = 258 bytes
    std::vector<uint8_t> buf{0x01, 0x02};
    std::vector<uint8_t> expected;
    expected.reserve(258);
    for (size_t i = 0; i < 258; ++i) {
        const auto byte = static_cast<uint8_t>(i & 0xFF);
        buf.push_back(byte);
        expected.push_back(byte);
    }
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<2>();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(*res, expected);
}

TEST(ReadVariableLengthBytesTest, TruncatedLengthPrefixReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0x00, 0x01};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<4>();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadVariableLengthBytesTest, TruncatedPayloadReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0x05, 0xAA, 0xBB};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<1>();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadVariableLengthBytesTest, EmptyBufferReturnsOutOfRange) {
    const std::vector<uint8_t> buf{};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<1>();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadVariableLengthBytesTest, HugeDeclaredLengthReturnsOutOfRange) {
    const std::vector<uint8_t> buf{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_variable_length_bytes<8>();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

// --- read_uuid_v4 ---

TEST(ReadUuidV4Test, Success) {
    const std::vector<uint8_t> buf{
        0x55, 0x0E, 0x84, 0x00, 0xE2, 0x9B, 0x41, 0xD4,
        0xA7, 0x16, 0x44, 0x66, 0x55, 0x44, 0x00, 0x00,
    };
    PacketDecoder decoder(buf);

    const auto res = decoder.read_uuid_v4();
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ((std::vector<uint8_t>(res->begin(), res->end())), buf);
}

TEST(ReadUuidV4Test, SequentialSuccess) {
    const std::vector<uint8_t> uuid1{
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    };
    const std::vector<uint8_t> uuid2{
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    };
    std::vector<uint8_t> buf = uuid1;
    buf.insert(buf.end(), uuid2.begin(), uuid2.end());
    PacketDecoder decoder(buf);

    const auto r1 = decoder.read_uuid_v4();
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ((std::vector<uint8_t>(r1->begin(), r1->end())), uuid1);

    const auto r2 = decoder.read_uuid_v4();
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ((std::vector<uint8_t>(r2->begin(), r2->end())), uuid2);
}

TEST(ReadUuidV4Test, EmptyBufferReturnsOutOfRange) {
    const std::vector<uint8_t> buf{};
    PacketDecoder decoder(buf);

    const auto res = decoder.read_uuid_v4();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

TEST(ReadUuidV4Test, InsufficientBytesReturnsOutOfRange) {
    const std::vector<uint8_t> buf{
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
    };
    PacketDecoder decoder(buf);

    const auto res = decoder.read_uuid_v4();
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), DecodingError::OutOfRange);
}

// --- sequential mixed reads ---

TEST(SequentialDecodingTest, MixedMethodsInSequence) {
    const std::vector<uint8_t> expected_uuid{
        0x55, 0x0E, 0x84, 0x00, 0xE2, 0x9B, 0x41, 0xD4,
        0xA7, 0x16, 0x44, 0x66, 0x55, 0x44, 0x00, 0x00,
    };
    const std::vector<uint8_t> expected_payload{'k', 'e', 'y', '1'};

    // clang-format off
    const std::vector<uint8_t> buf{
        // u8: 0x01
        0x01,
        // u16: 0x1234
        0x12, 0x34,
        // u64: 0x0102030405060708
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        // variable_length_bytes<2>: length 4, "key1"
        0x00, 0x04, 'k', 'e', 'y', '1',
        // uuid_v4: 16 bytes
        0x55, 0x0E, 0x84, 0x00, 0xE2, 0x9B, 0x41, 0xD4,
        0xA7, 0x16, 0x44, 0x66, 0x55, 0x44, 0x00, 0x00,
    };
    // clang-format on
    PacketDecoder decoder(buf);

    const auto u8_val = decoder.read_u8();
    ASSERT_TRUE(u8_val.has_value());
    EXPECT_EQ(*u8_val, 0x01);

    const auto u16_val = decoder.read_u16();
    ASSERT_TRUE(u16_val.has_value());
    EXPECT_EQ(*u16_val, uint16_t{0x1234});

    const auto u64_val = decoder.read_u64();
    ASSERT_TRUE(u64_val.has_value());
    EXPECT_EQ(*u64_val, uint64_t{0x0102030405060708});

    const auto payload = decoder.read_variable_length_bytes<2>();
    ASSERT_TRUE(payload.has_value());
    EXPECT_EQ(*payload, expected_payload);

    const auto uuid = decoder.read_uuid_v4();
    ASSERT_TRUE(uuid.has_value());
    EXPECT_EQ((std::vector<uint8_t>(uuid->begin(), uuid->end())), expected_uuid);

    const auto eof = decoder.read_u8();
    ASSERT_FALSE(eof.has_value());
    EXPECT_EQ(eof.error(), DecodingError::OutOfRange);
}
