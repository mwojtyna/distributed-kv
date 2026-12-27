#ifndef PACKETS_HPP
#define PACKETS_HPP
#include <boost/uuid/uuid.hpp>

#include <cstdint>

namespace protolib {
enum class Operation : uint8_t {
    GET = 0x00,
    PUT = 0x01,
    DEL = 0x02,
    RET = 0x03,
    REPL_GET = 0x04,
    REPL_PUT = 0x05,
    REPL_DEL = 0x06,
    REPL_ACK = 0x07,
    Count,
};
constexpr uint8_t OperationCount = static_cast<uint8_t>(Operation::Count);

enum class RetStatus : uint8_t {
    OK = 0x00,
    NOT_FOUND = 0x01,
    ERR_NO_QUORUM = 0x03,
    ERR_BAD_REQUEST = 0x04,
    ERR_UNKNOWN = 0x05
};

enum class AckStatus : uint8_t {
    OK = 0x00,
    NOT_FOUND = 0x01,
    TOMBSTONE = 0x02,
    ERR_BAD_REQUEST = 0x04,
    ERR_UNKNOWN = 0x05
};

// ---- Structs for passing data from decoded packets, only containing relevant information.

using key_length_t = uint8_t;
using value_length_t = uint16_t;
using keyy_t = std::string; // key_t is already defined somewhere
using value_t = std::vector<uint8_t>;
using request_id_t = boost::uuids::uuid;
using timestamp_t = uint64_t;

struct GetPacket {
    key_length_t key_length;
    keyy_t key;
    request_id_t request_id;
};
struct ReplGetPacket : GetPacket {};

struct PutPacket {
    key_length_t key_length;
    value_length_t value_length;
    keyy_t key;
    value_t value;
    timestamp_t timestamp;
    request_id_t request_id;
};
struct ReplPutPacket : PutPacket {};

struct DelPacket {
    key_length_t key_length;
    keyy_t key;
    timestamp_t timestamp;
    request_id_t request_id;
};
struct ReplDelPacket : DelPacket {};

struct RetPacket {
    RetStatus status;
    value_length_t value_length;
    value_t value;
    request_id_t request_id;
};

struct ReplAckPacket {
    AckStatus status;
    value_length_t value_length;
    value_t value;
    request_id_t request_id;
    request_id_t write_id;
    std::uint64_t timestamp;
};
} // namespace protolib

#endif //PACKETS_HPP
