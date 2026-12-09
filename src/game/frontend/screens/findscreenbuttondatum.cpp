#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "core/preserve.h"
#include "game/string/string.h"

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {
namespace {

struct ScreenButtonHistoryRecord {
    std::uint32_t key;
    std::uint8_t state;
    std::uint8_t reserved[3];
    std::uint32_t ownerFilter;
};
static_assert(sizeof(ScreenButtonHistoryRecord) == 0xc);
static_assert(offsetof(ScreenButtonHistoryRecord, state) == 4);
static_assert(offsetof(ScreenButtonHistoryRecord, ownerFilter) == 8);

constexpr std::size_t kScreenButtonHistoryCount = 50;
constexpr std::uint32_t kAnyOwner = 0xffffffffu;

constinit ScreenButtonHistoryRecord rememberedButtons[kScreenButtonHistoryCount]{};

ScreenButtonHistoryRecord* ScreenButtonHistoryRows() {
    return rememberedButtons;
}

const void* ReadCurrentButtonHistoryOwner() {
    return *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
}

std::uint32_t ReadButtonHistoryOwnerFilter(const void* owner) {
    return *reinterpret_cast<const volatile std::uint32_t*>(
        static_cast<const char*>(owner) + 0x12cu);
}

// 0x00571E00. Capture the owner pointer once, then read its filter only
// after a matching key with a non-wildcard record filter.
ScreenButtonHistoryRecord* FindScreenButtonHistoryRecord(unsigned key) {
    const void* const owner = ReadCurrentButtonHistoryOwner();
    auto* const rows = ScreenButtonHistoryRows();
    for (std::size_t i = 0; i < kScreenButtonHistoryCount; ++i) {
        const volatile auto& row = rows[i];
        if (row.key != key) {
            continue;
        }
        const auto filter = row.ownerFilter;
        if (filter == kAnyOwner || ReadButtonHistoryOwnerFilter(owner) == filter) {
            return &rows[i];
        }
    }
    return nullptr;
}

// 0x00571E50. The first zero key is the first available slot.
ScreenButtonHistoryRecord* FindFirstFreeScreenButtonRecord() {
    auto* const rows = ScreenButtonHistoryRows();
    for (std::size_t i = 0; i < kScreenButtonHistoryCount; ++i) {
        const volatile auto& row = rows[i];
        if (row.key == 0) {
            return &rows[i];
        }
    }
    return nullptr;
}

}  // namespace

// The raw entry takes the key in EBX, returns the record pointer in EAX,
// and consumes no stack arguments.
NFS_TAKE_EBX_CDECL_R(0, void*, FindScreenButtonDatum, (unsigned),
                     FindScreenButtonHistoryRecord)
NFS_BIND_CODE(0x00571e00, nfs::frontend::FindScreenButtonDatum);
NFS_DIAGNOSTIC_CODE(0x00571e00, nfs::frontend::FindScreenButtonDatum);
NFS_BIND_CODE(0x00571e50, nfs::frontend::FindFirstFreeScreenButtonRecord);
NFS_DIAGNOSTIC_CODE(0x00571e50, nfs::frontend::FindFirstFreeScreenButtonRecord);

// 0x00571E80. Callers use the low result byte.
unsigned char ButtonByte_571e80(const char* screen) {
    const volatile auto* const row = FindScreenButtonHistoryRecord(str::HashUpperUnsigned(screen));
    return row != nullptr ? row->state : std::uint8_t{0};
}

// 0x00571EB0. On a hit only the state byte changes. A new slot gets a
// fresh hash; keep the original order of the owner load and the row writes.
void SetLastButton_571eb0(const char* screen, unsigned char state) {
    if (volatile auto* const row = FindScreenButtonHistoryRecord(str::HashUpperUnsigned(screen))) {
        row->state = state;
        return;
    }
    volatile auto* const row = FindFirstFreeScreenButtonRecord();
    if (row == nullptr) {
        return;
    }
    row->key = str::HashUpperUnsigned(screen);
    const void* const owner = ReadCurrentButtonHistoryOwner();
    row->state = state;
    row->ownerFilter = ReadButtonHistoryOwnerFilter(owner);
}

NFS_BIND_CODE(0x00571e80, nfs::frontend::ButtonByte_571e80);
NFS_DIAGNOSTIC_CODE(0x00571e80, nfs::frontend::ButtonByte_571e80);
NFS_BIND_CODE(0x00571eb0, nfs::frontend::SetLastButton_571eb0);
NFS_DIAGNOSTIC_CODE(0x00571eb0, nfs::frontend::SetLastButton_571eb0);

}  // namespace nfs::frontend
