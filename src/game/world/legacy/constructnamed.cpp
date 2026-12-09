#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/parameters/parameteraccessorblend.h"
#include "game/world/parameters/parameteraccessor.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
void* GetParameterMapsManager();
}  // namespace nfs::sweep19
namespace nfs::world {
void* GetAutoParameterAccessors_7585b0();
}  // namespace nfs::world



// ConstructNamed, ConstructNamedFive, ConstructNamedPair, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00460BF0, bStringHash, cdecl; ours, in src/game/string/string.cpp.
using HashFn = unsigned(const void* text);

// 0x0075E810 and 0x007585B0, both cdecl with no arguments and a bare `ret`.
// Each answers its own singleton, building it on the first call -- the guard
// bytes are 0x009B37C0 and 0x009B37B4. The first is ours already, in
// src/game/world/parameters/getparametermapsmanager.cpp; the second is not.
using RegistryFn = void*();
using ListHeadFn = void*();

// 0x007586B0, thiscall with three stack arguments, `ret 0xC`. Answers
// non-zero when the registry already knows that name.
using AnnounceFn = int NFS_THISCALL(void* registry, unsigned hash, void* what,
                                    int flag);

// Puts a link at the back of the circle whose head object is `head`: the
// link's +0x00 is the head and its +0x04 the one that was last.
void PushBack(void* head, void* link) {
    void* const back = At<void*>(head, 0x04);
    At<void*>(back, 0x00) = link;
    At<void*>(head, 0x04) = link;
    At<void*>(link, 0x04) = back;
    At<void*>(link, 0x00) = head;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0075E850 -- build one of the family and hang it on the list unless the
// registry already has that name.
//
// thiscall, one stack argument, `ret 0x4`, and the answer is the object
// itself (`mov eax,esi` at 0x0075E8A1) the way MSVC has every constructor
// answer it. Seven callers, two of them the two below.
//
// The name goes into +0x14 before it is hashed (0x0075E867, while `eax` is
// still the argument) and the hash into +0x10 after (0x0075E878).
//
// The three words pushed at 0x0075E875 belong to 0x007586B0, not to
// 0x0075E810: the registry is what 0x0075E810 answers, and it goes into `ecx`
// at 0x0075E880. Only when the registry says no is the link put on the list.
void* NFS_THISCALL ConstructNamed_75e850(void* self, const void* name) {
    auto* const accessor = static_cast<::nfs::world::ParameterAccessor*>(self);
    accessor->field_0 = reinterpret_cast<void*>(NFS_AT(rdata_008B4C60));
    accessor->field_c = nullptr;
    // Both writes to +0x10 are four bytes wide and both are written here as
    // `unsigned`. Written as a pointer and then as a number they would be two
    // access types over one address, and the compiler would be free to put
    // the clearing after the hash.
    accessor->field_10_bits = 0u;
    accessor->field_14 = name;
    accessor->field_18 = 0;

    const unsigned hash = ::nfs::CodeAt<HashFn>(0x00460bf0u)(name);
    accessor->field_10_bits = hash;

    void* const registry = ::nfs::Named<RegistryFn>(&::nfs::sweep19::GetParameterMapsManager)();
    if (::nfs::CodeAt<AnnounceFn>(0x007586b0u)(registry, hash, self, 0) ==
        0) {
        PushBack(::nfs::Named<ListHeadFn>(&::nfs::world::GetAutoParameterAccessors_7585b0)(),
                 &accessor->field_4);
    }
    return self;
}

// ---------------------------------------------------------------------------
// 0x0075E8B0 -- the same, with two more words of its own and its own table.
//
// thiscall, one stack argument, `ret 0x4`, answers the object. No caller in
// the image.
void* NFS_THISCALL ConstructNamedPair_75e8b0(void* self, const void* name) {
    auto* const blend = static_cast<::nfs::world::ParameterAccessorBlend*>(self);
    ConstructNamed_75e850(self, name);
    blend->field_1c = nullptr;
    At<void*>(self, 0x20) = nullptr;
    At<void*>(self, 0x00) = reinterpret_cast<void*>(NFS_AT(parameterBlendDispatch));
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075e850, nfs::world::ConstructNamed_75e850);
NFS_DIAGNOSTIC_CODE(0x0075e850, nfs::world::ConstructNamed_75e850);
NFS_BIND_CODE(0x0075e8b0, nfs::world::ConstructNamedPair_75e8b0);
NFS_DIAGNOSTIC_CODE(0x0075e8b0, nfs::world::ConstructNamedPair_75e8b0);
