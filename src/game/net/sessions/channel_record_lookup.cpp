#include "game/net/sessions/channel_record_table.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"

#include "core/hook.h"

#include <bit>

namespace nfs::net {

namespace {
// Only the key table is used by this search. The remaining descriptor words
// retain their established twenty-byte stride and their existing owners.
struct __attribute__((may_alias)) ChannelDescriptor {
    void* volatile keyTable;
    unsigned char unk_04[0x10];
};
static_assert(sizeof(ChannelDescriptor) == 0x14);

const ChannelDescriptor* Descriptors(const void* session) {
    const auto* const field = static_cast<const unsigned char*>(session) + 0x1834;
    return *reinterpret_cast<const ChannelDescriptor* const volatile*>(field);
}
}  // namespace

RecordCell* ChannelRecordTable::FindRoomName(
        NetworkNameTable* table, const volatile unsigned* nameCell) {
    NetworkNameTable::Rewind(table);
    auto* cell = reinterpret_cast<RecordCell*>(NetworkNameTable::Next(table, nullptr));
    if (cell == nullptr) {
        return nullptr;
    }

    // 844D8C holds the public name argument only after the initial walk calls.
    const char* const name = reinterpret_cast<const char*>(*nameCell);
    do {
        void* const record = RecordCell::Read(cell);
        const char* const roomName = static_cast<const char*>(record) + 0x20;
        if (::nfs::net::ProtocolAscii::CompareNoCase(roomName, name) == 0) {
            return cell;
        }
        cell = reinterpret_cast<RecordCell*>(NetworkNameTable::Next(table, nullptr));
    } while (cell != nullptr);
    return nullptr;
}

RecordCell* ChannelRecordTable::FindBorrowed(const volatile unsigned* arguments) {
    const void* const session = reinterpret_cast<const void*>(arguments[0]);
    const ChannelDescriptor* const descriptors = Descriptors(session);
    // The descriptor pointer is read even when the channel is out of range.
    const unsigned channelWord = arguments[1];
    const int channel = std::bit_cast<int>(channelWord);
    if (channel < 0 || channel >= 0x1d) {
        return nullptr;
    }
    if (descriptors == nullptr) {
        return nullptr;
    }
    void* const table = descriptors[channel].keyTable;
    if (table == nullptr) {
        return nullptr;
    }
    if (channel == 0) {
        return FindRoomName(NetworkNameTable::Borrow(table), arguments + 2);
    }
    const char* const name = reinterpret_cast<const char*>(arguments[2]);
    return static_cast<RecordCell*>(::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(table), name));
}

RecordCell* ChannelRecordTable::FindByName(const void*, int, const char*) {
    // Borrow the original cdecl argument cells; in particular, do not snapshot
    // the name before the channel-zero iterator has initialized and advanced.
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&FindBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x00844d40, nfs::net::ChannelRecordTable::FindByName);
NFS_DIAGNOSTIC_CODE(0x00844d40, nfs::net::ChannelRecordTable::FindByName);
