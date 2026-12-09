#include "game/audio/banks/message_bank_row_state.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// RefreshBanks, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00832B54, 84 bytes. When the bank system is up (0x009C2C0C) it records
// `time` at 0x009C2BF4, and when the bank table 0x009C2C10 exists it walks
// its *0x009C2C18 eight-byte entries: a set record (+4) with bit 0x80 of
// its byte +4 is cleared (0x00832A00) and re-marked (0x00832A5C), both
// cdecl with one word. Cdecl, `ret`.

void RefreshBanks_832b54(int time) {
    if (Global<int>(NFS_AT(bss_009C2C0C)) == 0) {
        return;
    }
    Global<int>(NFS_AT(bss_009C2BF4)) = time;
    const auto& state = record_table_detail::TableState();
    if (state.slotAddress == 0) {
        return;
    }
    for (int index = 0; index < static_cast<int>(state.capacity); ++index) {
        auto* const table = reinterpret_cast<unsigned char*>(state.slotAddress);
        void* const record = At<void*>(table, index * 8u + 4u);
        if (record != nullptr && (At<unsigned char>(record, 0x4) & 0x80) != 0) {
            MessageBankRowState::ClearBitmap(record);
            MessageBankRowState::MarkBitmapRange(record);
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00832b54, nfs::audio::RefreshBanks_832b54);
NFS_DIAGNOSTIC_CODE(0x00832b54, nfs::audio::RefreshBanks_832b54);
