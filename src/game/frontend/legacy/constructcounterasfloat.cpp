#include "game/frontend/types/fe_color_channels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::frontend {

// =========================================================== unknown ====

using nfs::b15::At;
using nfs::b15::Bytes;
using nfs::b15::Global;

unsigned NFS_THISCALL PackClamped_5b2d80(const void* self) {
    return static_cast<const FEColorChannels*>(self)->PackClamped();
}


// 0x00586D90. The payload of the first entry the object owns, or nothing.
// The odd part is the empty answer: the original loads zero and immediately
// overwrites it with twelve, so an object whose +0x24 chain ends in null
// answers the constant 0xC rather than null.
void* NFS_THISCALL FirstPayload_586d90(void* self) {
    if (At<void*>(self, 0x10) == Bytes(self, 0x10)) {
        return nullptr;
    }
    char* const owner = At<char*>(self, 0x24);
    if (owner == nullptr) {
        return nullptr;
    }
    char* const entry = At<char*>(owner, 0xc);
    if (entry == nullptr) {
        return reinterpret_cast<void*>(0xcu);
    }
    return entry - 4 + 0xc;
}

// 0x00739850. Four-byte rows behind the pointer at 0x009B09BC, indexed by
// the UNSIGNED word at +0x8 of the object.
void* NFS_THISCALL RowAt_739850(void* self) {
    const unsigned index = At<unsigned short>(self, 0x8);
    return Global<char*>(NFS_AT(bss_009B09BC)) + index * 4u;
}

// 0x00516E30. Push a value into +0x18, keeping the old one at +0x1C. The
// old value is what comes back.
// 0x0056D720. Four-byte slots at +0x12, bounded UNSIGNED by 0x96.


// 0x0056F180. The mask at +0xC met the argument in both halves?
unsigned NFS_THISCALL BothHalves_56f180(void* self, unsigned mask) {
    const unsigned both = At<unsigned>(self, 0xc) & mask;
    if ((both & 0xffff0000u) == 0u) {
        return 0u;
    }
    if ((both & 0x0000ffffu) == 0u) {
        return 0u;
    }
    return 1u;
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b2d80, nfs::frontend::PackClamped_5b2d80);
NFS_DIAGNOSTIC_CODE(0x005b2d80, nfs::frontend::PackClamped_5b2d80);
NFS_BIND_CODE(0x00586d90, nfs::frontend::FirstPayload_586d90);
NFS_DIAGNOSTIC_CODE(0x00586d90, nfs::frontend::FirstPayload_586d90);
NFS_BIND_CODE(0x00739850, nfs::frontend::RowAt_739850);
NFS_DIAGNOSTIC_CODE(0x00739850, nfs::frontend::RowAt_739850);
NFS_BIND_CODE(0x0056f180, nfs::frontend::BothHalves_56f180);
NFS_DIAGNOSTIC_CODE(0x0056f180, nfs::frontend::BothHalves_56f180);
