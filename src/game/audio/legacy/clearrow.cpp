#include "game/audio/banks/message_bank_record_table.h"
#include "game/audio/banks/message_bank_layout.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// ClearRow, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x00832BD9, 68 bytes. When the bank table at 0x009C2C10 exists and the
// value is found in it (0x008328FA, not negative), takes the record from
// the table's pair at +4 and, when its byte +6 count is above zero, clears
// the first byte of its row (0x0083264D) and sets the following count
// bytes to 0xFF; the count is reread after each store, as in the original.
// cdecl, ret.

void ClearRow_832bd9(const void* value) {
    auto* const table = reinterpret_cast<unsigned char*>(record_table_detail::TableState().slotAddress);
    if (table == nullptr) {
        return;
    }
    const int index = MessageBankRecordTable::IndexOf(value);
    if (index < 0) {
        return;
    }
    unsigned char* const record = At<unsigned char*>(table, index * 8 + 4);
    if (record[6] == 0u) {
        return;
    }
    unsigned char* const row = MessageBankLayout::Rows(record);
    row[0] = 0u;
    for (int i = 0; i < static_cast<int>(record[6]); ++i) {
        row[i + 1] = 0xffu;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00832bd9, nfs::audio::ClearRow_832bd9);
NFS_DIAGNOSTIC_CODE(0x00832bd9, nfs::audio::ClearRow_832bd9);
