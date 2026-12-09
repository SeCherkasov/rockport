#include "game/net/legacy/documentparserprefix.h"
#include "game/net/sessions/channel_record_table.h"
#include <cstring>
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

namespace detail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace detail

// 0x00835B40. An index lives at +0x58 and selects a word out of the array
// that starts at +0x18. Nothing bounds it in the original either.
unsigned SelectedWord_835b40(const void* self) {
    const unsigned index = static_cast<unsigned>(
        static_cast<const DocumentParserRuntimePrefix*>(self)->field_58);
    unsigned word;
    const unsigned address = reinterpret_cast<unsigned>(self) + 0x18u + index * 4u;
    std::memcpy(&word, reinterpret_cast<const void*>(address), sizeof(word));
    return word;
}

// 0x00844A10. Twenty-byte records behind the pointer at +0x1834; this one
// answers the second word of the record, 0x00844A30 below the first. A null
// table answers zero instead of faulting.
void* ChannelRecordTable::MemberList(const void* session, unsigned channel) {
    const char* const table = detail::At<const char*>(session, 0x1834);
    if (table == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<void*>(
        *reinterpret_cast<const unsigned*>(table + channel * 20u + 4u));
}

// 0x00844A30. The first word of the same record.
void* ChannelRecordTable::KeyTable(const void* session, unsigned channel) {
    const char* const table = detail::At<const char*>(session, 0x1834);
    if (table == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<void*>(
        *reinterpret_cast<const unsigned*>(table + channel * 20u));
}

// 0x0083AF60. Pack a dotted decimal into four bytes, one component per byte,
// low component last. A null string answers the fallback. Each digit does
// byte = byte * 10 + digit on the LOW byte only, but the carry out of that
// is or'd into the whole word, exactly as the original's lea/or pair leaves
// it; anything that is neither a digit nor a dot ends the walk.
unsigned PackVersion_83af60(const char* text, unsigned fallback) {
    if (text == nullptr) {
        return fallback;
    }
    unsigned packed = 0u;
    for (;;) {
        const unsigned char c = static_cast<unsigned char>(*text);
        if (c >= '0' && c <= '9') {
            const unsigned low = (packed & 0xffu) * 10u + (c & 0xfu);
            packed = (packed & 0xffffff00u) | low;
            ++text;
            continue;
        }
        if (c != '.') {
            return packed;
        }
        packed <<= 8;
        ++text;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00835b40, nfs::net::SelectedWord_835b40);
NFS_DIAGNOSTIC_CODE(0x00835b40, nfs::net::SelectedWord_835b40);
NFS_BIND_CODE(0x00844a10, nfs::net::ChannelRecordTable::MemberList);
NFS_DIAGNOSTIC_CODE(0x00844a10, nfs::net::ChannelRecordTable::MemberList);
NFS_BIND_CODE(0x00844a30, nfs::net::ChannelRecordTable::KeyTable);
NFS_DIAGNOSTIC_CODE(0x00844a30, nfs::net::ChannelRecordTable::KeyTable);
NFS_BIND_CODE(0x0083af60, nfs::net::PackVersion_83af60);
NFS_DIAGNOSTIC_CODE(0x0083af60, nfs::net::PackVersion_83af60);
