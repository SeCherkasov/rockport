#include "game/car/original_data/objects.h"
#include "core/opaque.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::hash {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006743A0. Ninety-six records of two hundred and sixty-four bytes each,
// starting at +0x10: a cleared word, a word of all ones, and sixty-four words
// cleared behind them. The head keeps the same pair and the count.
void* NFS_THISCALL ConstructRecordTable_6743a0(void* self) {
    for (unsigned index = 0u; index < 0x60u; ++index) {
        char* const record = static_cast<char*>(self) + 0x10u + index * 0x108u;
        At<unsigned>(record, 0x0) = 0u;
        At<unsigned>(record, 0x4) = 0xffffffffu;
        ::nfs::ZeroWordsBlock(record + 0x8, 0x40u);
    }
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = 0xffffffffu;
    At<unsigned>(self, 0xc) = 0x60u;
    return self;
}

namespace {

void* InitializeSharedRecordTable() {
    return ConstructRecordTable_6743a0(OpaqueAt<void>(NFS_AT(bss_009261C0)));
}

}  // namespace

}  // namespace nfs::hash

NFS_BIND_CODE(0x006743a0, nfs::hash::ConstructRecordTable_6743a0);
NFS_DIAGNOSTIC_CODE(0x006743a0, nfs::hash::ConstructRecordTable_6743a0);

NFS_BIND_CODE(0x00887bf0, nfs::hash::InitializeSharedRecordTable);
NFS_DIAGNOSTIC_CODE(0x00887bf0, nfs::hash::InitializeSharedRecordTable);
