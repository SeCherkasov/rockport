#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/particles/emitterlibraryheader.h"

namespace nfs::render {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

// The step from one record of the chain to the next: a fixed head and as many
// blocks of 0x30 as the count at +0x0A asks for.
inline char* NextRecord(char* record) {
    return record + 0x50 + At<unsigned short>(record, 0xa) * 0x30u;
}

}  // namespace

// 0x004FEDA0. The record after the one `index` steps along, and nothing when
// the one it stopped on is empty. A negative index answers nothing.
void* EmitterLibraryHeader::TriggerCells(int index) {
    char* record = reinterpret_cast<char*>(this) + 0x10;
    if (index < 0) {
        return nullptr;
    }
    for (int step = 0; step < index; ++step) {
        record = NextRecord(record);
    }
    return At<unsigned short>(record, 0xa) != 0 ? record + 0x50 : nullptr;
}

// 0x004FEE10. The chain walked once and marked as walked. Nothing is answered
// and nothing else is written: the walk is the original's and is kept as it
// stands.
void EmitterLibraryHeader::PrepareRecords() {
    if (recordsPrepared != 0u) {
        return;
    }
    int left = recordCount;
    char* record = reinterpret_cast<char*>(this) + 0x10;
    for (; left > 0; --left) {
        record = ::nfs::Opaque(NextRecord(record));
    }
    ::nfs::Keep(record);
    recordsPrepared = 1u;
}

void* NFS_THISCALL EmitterLibraryHeader_GetLibraryTriggers(void* self, int index) {
    return static_cast<EmitterLibraryHeader*>(self)->TriggerCells(index);
}
void NFS_THISCALL EmitterLibraryHeader_EndianSwap(void* self) {
    static_cast<EmitterLibraryHeader*>(self)->PrepareRecords();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004feda0, nfs::render::EmitterLibraryHeader_GetLibraryTriggers);
NFS_DIAGNOSTIC_CODE(0x004feda0, nfs::render::EmitterLibraryHeader_GetLibraryTriggers);
NFS_BIND_CODE(0x004fee10, nfs::render::EmitterLibraryHeader_EndianSwap);
NFS_DIAGNOSTIC_CODE(0x004fee10, nfs::render::EmitterLibraryHeader_EndianSwap);
