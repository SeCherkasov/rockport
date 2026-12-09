#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// The question is only put if the field holds something and a counter somewhere
// else has got far enough.
template <unsigned Field, auto Global, unsigned Target>
unsigned NFS_THISCALL AskIfLevelHighEnough(void* self, void* a) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return 0u;
    }
    void* state = *reinterpret_cast<void**>(Global.Address());
    if (At<int>(state, 0x19c) < 2) {
        return 0u;
    }
    return CodeAt<unsigned(void*, void*)>(Target)(field, a);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x0078c760, nfs::shape10::AskIfLevelHighEnough<0xf8u, NFS_COPY_LOCATION(bss_0091CF90), 0x8376d0u>);
NFS_DIAGNOSTIC_CODE(0x0078c760, nfs::shape10::AskIfLevelHighEnough<0xf8u, NFS_COPY_LOCATION(bss_0091CF90), 0x8376d0u>);

}  // namespace
