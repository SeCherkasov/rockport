#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/file/legacy/file.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/world/streaming/carloader.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
long double FrameBudget_65c770();
void NFS_THISCALL CarLoader_ServiceLoading(void* self);
}  // namespace nfs::world



// Bodies of zWorld.obj that have no file of their own yet.

namespace nfs::sweep03 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00733200
bool NFS_THISCALL IsField1144InSet(void* self) {
    // All four `je` go to `xor eax,eax`; `mov eax,0x1` sits on the fall-
    // through. The listed values are the ones that answer false.
    unsigned v = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1144;
    return !(v == 0u || v == 4u || v == 5u || v == 6u);
}

}  // namespace nfs::sweep03

namespace nfs::world {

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

}  // namespace nfs::world

namespace nfs::sweep28 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

}  // namespace nfs::sweep28

namespace nfs::sweep03 {

unsigned char NFS_THISCALL GetFlagAt61(void* self, unsigned index) {
    if (index >= 0x17u) {
        return 1;
    }
    void* elem = At<void*>(self, index * 4u + 0x34u);
    return At<unsigned char>(elem, 0x61);
}

}  // namespace nfs::sweep03

namespace nfs::sweep19 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using ThisOnlyFn = void NFS_THISCALL(void*);

}  // namespace

// 0x0075C760. Starts a timed step. State 2 falls back to state 1 and does
// nothing else; any other non-zero state is left alone. From zero the clock
// at 0x0065C770 is stamped into +0x18, the two arguments are recorded when
// the first is set, and -- if the state is still zero -- 0x0075BED0 runs.
void NFS_THISCALL BeginStep_75c760(void* self, void* first, void* second) {
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(self);
    const unsigned state = carloader->field_14;
    if (state != 0u) {
        if (state != 2u) {
            return;
        }
        carloader->field_14 = 1u;
        return;
    }
    // Ours now (FrameBudget_65c770) -- CodeAt, not OriginalAt.
    carloader->field_18 = static_cast<float>(::nfs::Named<long double()>(&::nfs::world::FrameBudget_65c770)());
    if (first != nullptr) {
        carloader->field_0 = first;
        carloader->field_4 = second;
    }
    if (carloader->field_14 == 0u) {
        ::nfs::Named<ThisOnlyFn>(&::nfs::world::CarLoader_ServiceLoading)(self);
    }
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00733200, nfs::sweep03::IsField1144InSet);
NFS_DIAGNOSTIC_CODE(0x00733200, nfs::sweep03::IsField1144InSet);
NFS_BIND_CODE(0x0073e5a0, nfs::sweep03::GetFlagAt61);
NFS_DIAGNOSTIC_CODE(0x0073e5a0, nfs::sweep03::GetFlagAt61);
NFS_BIND_CODE(0x0075c760, nfs::sweep19::BeginStep_75c760);
NFS_DIAGNOSTIC_CODE(0x0075c760, nfs::sweep19::BeginStep_75c760);
