#include "game/car/render/car_render_name_directory.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/car/original_data/objects.h"
#include "game/car/parts/partslots.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::car {
namespace {
using DirectoryWord = unsigned __attribute__((may_alias));
struct IdNameRow {
    unsigned id;
    unsigned nameAddress;
};
static_assert(sizeof(IdNameRow) == 8);
static_assert(offsetof(IdNameRow, nameAddress) == 4);

constexpr unsigned kStoredNameCount = sizeof(::nfs::copy::Data_00904930) / sizeof(void*);
constexpr unsigned kNativeNameCount = kStoredNameCount + 2;
static_assert(kNativeNameCount == 0x36);

unsigned NameWordAddress(unsigned index) {
    // The stock scan includes these two mutable words after its 52 names.
    // Read the same cells explicitly, regardless of where the linker puts them.
    if (index == kStoredNameCount) return NFS_AT(carStreamingHeapWord);
    if (index == kStoredNameCount + 1) return NFS_AT(data_00904A04);
    return NFS_AT(data_00904930) + index * 4u;
}

unsigned ReadDirectoryWord(unsigned address) {
    return *reinterpret_cast<const volatile DirectoryWord*>(address);
}
const char* ReadName(unsigned row) {
    return reinterpret_cast<const char*>(
        ReadDirectoryWord(row + offsetof(IdNameRow, nameAddress)));
}

// Re-read the result only after Compare: the original retains the row index,
// rather than a preloaded identifier, across the string callback.
bool FindIdInRows(const char* name, unsigned firstRow, unsigned count,
                  unsigned stride, unsigned& id) {
    for (unsigned index = 0; index < count; ++index) {
        const unsigned row = firstRow + index * stride;
        if (::nfs::str::Compare(name, ReadName(row)) == 0) {
            id = ReadDirectoryWord(row);
            return true;
        }
    }
    return false;
}
}  // namespace

unsigned CarRenderNameDirectory::FindExtendedId(const char* name) {
    unsigned id;
    if (FindIdInRows(name, NFS_AT(data_009053E0), kSlotCount, sizeof(PartSlot), id)) {
        return id;
    }
    const auto* const tailName = reinterpret_cast<const char*>(
        ReadDirectoryWord(NFS_AT(data_009057F8)));
    if (::nfs::str::Compare(name, tailName) == 0) {
        return ReadDirectoryWord(NFS_AT(data_009057F4));
    }
    return 0xffffffffu;
}

unsigned CarRenderNameDirectory::FindId(const char* name) {
    unsigned id;
    if (FindIdInRows(name, NFS_AT(data_009044D8), 139,
                     sizeof(IdNameRow), id)) {
        return id;
    }
    return 0xffffffffu;
}

const char* CarRenderNameDirectory::NameAt(int index) {
    const unsigned ordinal = static_cast<unsigned>(index);
    if (ordinal >= kNativeNameCount) return nullptr;
    return reinterpret_cast<const char*>(
        *reinterpret_cast<const DirectoryWord*>(NameWordAddress(ordinal)));
}

int CarRenderNameDirectory::FindCaseFoldedIndex(const char* name) {
    for (unsigned index = 0; index < kNativeNameCount; ++index) {
        const char* candidate = reinterpret_cast<const char*>(
            ReadDirectoryWord(NameWordAddress(index)));
        if (::nfs::str::CompareNoCase(name, candidate) == 0) {
            return static_cast<int>(index);
        }
    }
    return -1;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0073a090, nfs::car::CarRenderNameDirectory::FindExtendedId);
NFS_DIAGNOSTIC_CODE(0x0073a090, nfs::car::CarRenderNameDirectory::FindExtendedId);
NFS_BIND_CODE(0x0073a150, nfs::car::CarRenderNameDirectory::FindId);
NFS_DIAGNOSTIC_CODE(0x0073a150, nfs::car::CarRenderNameDirectory::FindId);
NFS_BIND_CODE(0x0073a190, nfs::car::CarRenderNameDirectory::NameAt);
NFS_DIAGNOSTIC_CODE(0x0073a190, nfs::car::CarRenderNameDirectory::NameAt);
NFS_BIND_CODE(0x0073a1b0, nfs::car::CarRenderNameDirectory::FindCaseFoldedIndex);
NFS_DIAGNOSTIC_CODE(0x0073a1b0, nfs::car::CarRenderNameDirectory::FindCaseFoldedIndex);
