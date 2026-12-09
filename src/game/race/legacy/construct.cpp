#include "game/attrib/instances/attrib.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/race/legacy/class_008a36e0.h"
#include "game/race/original_data/objects.h"

namespace nfs::race {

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

// 0x005D92E0, 104 bytes. Constructor: vtable 0x008A36E0, and a 0x30-byte
// state from the runtime (0x652AD0) into +0x4 -- vtable 0x008A36EC, both
// states 1, levels zero, +0x4..+0x14 zero, the list sentinel at +0x28 empty
// (written twice, as the original does) -- or null when refused. The byte
// 0x0091DFD0 is cleared on both paths. Thiscall, no stack words, bare `ret`,
// answers `this`.
void* NFS_THISCALL Construct_5d92e0(void* self) {
    auto* const obj = static_cast<::nfs::race::Class_008A36E0*>(self);
    obj->field_0 = NFS_AT(rdata_008A36E0);
    unsigned char* const state =
        static_cast<unsigned char*>(::nfs::memory::runtime::Allocate(0x30));
    if (state != nullptr) {
        At<unsigned>(state, 0x0) = NFS_AT(rdata_008A36E0, 0xc);
        At<unsigned>(state, 0x20) = 0;
        At<unsigned>(state, 0x24) = 0;
        At<unsigned>(state, 0x18) = 1;
        At<unsigned>(state, 0x1c) = 1;
        unsigned char* const sentinel = state + 0x28;
        At<unsigned char*>(sentinel, 0x0) = sentinel;
        At<unsigned char*>(sentinel, 0x4) = sentinel;
        At<unsigned>(state, 0x4) = 0;
        At<unsigned>(state, 0x8) = 0;
        At<unsigned>(state, 0xc) = 0;
        At<unsigned>(state, 0x10) = 0;
        At<unsigned>(state, 0x14) = 0;
    }
    At<unsigned char*>(self, 0x4) = state;
    Global<unsigned char>(NFS_AT(bss_0091DFD0)) = 0;
    return self;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005d92e0, nfs::race::Construct_5d92e0);
NFS_DIAGNOSTIC_CODE(0x005d92e0, nfs::race::Construct_5d92e0);
