#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::net {

// 8505E0 writes each word; 850310 reads length/sequence and rewrites
// sequence/id for a generation notice. Signed and raw DWORD views coexist.
struct __attribute__((packed, may_alias)) DatagramRecordHeader {
    union {
        std::int32_t length_00;
        std::uint32_t length_bits_00;
    };
    std::uint32_t source_04;
    union {
        std::int32_t sequence_08;
        std::uint32_t sequence_bits_08;
    };
    union {
        std::int32_t id_0C;
        std::uint32_t id_bits_0C;
    };
};
static_assert(offsetof(DatagramRecordHeader, length_00) == 0x00);
static_assert(offsetof(DatagramRecordHeader, source_04) == 0x04);
static_assert(offsetof(DatagramRecordHeader, sequence_08) == 0x08);
static_assert(offsetof(DatagramRecordHeader, id_0C) == 0x0C);
static_assert(sizeof(DatagramRecordHeader) == 0x10);

// The receive API can write up to 0x220 bytes beginning with sequence and id at +8.
struct alignas(4) DatagramRecord {
    DatagramRecordHeader header;
    std::uint8_t payload[0x218];
};
static_assert(offsetof(DatagramRecord, payload) == 0x10);
static_assert(sizeof(DatagramRecord) == 0x228);

}  // namespace nfs::net
