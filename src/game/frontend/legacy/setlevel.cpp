#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/pursuitboard.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00595A40, 170 bytes. Sets the level +0x10: 1.0 (0x89096C) when the
// flag is set, else the argument capped to 0.99 (0x895C40) when strictly
// above it (mask 0x41 with jne, 0x00595A5C). An unchanged level (mask 0x44
// with jnp, 0x00595A72: only "equal" returns) does nothing; otherwise it is
// stored, and when it is not below 1.0 (mask 0x1 with jne, 0x00595A82) the
// object held through [0x92D87C] (null when 0x92D884 is clear, read as the
// original does) is asked through slot +0x20, the interface 0x5650B0 is
// found in its list +0x4 (0x5d59f0) and slot +0x4 of the result posts the
// string 0x532B5186 (0x56bb80, falling back to 0x9BB9CCC3) with 0x9D73BC15
// and 5. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL SetLevel_595a40(void* self, float level, bool full) {
    // `this` is the subobject at +0x30 whose table 0x008A2428 the
    // constructor 0x0059FC80 lays there; the fields are counted from the
    // start of the whole object.
    auto* const pursuit_board = reinterpret_cast<::nfs::frontend::PursuitBoard*>(
        static_cast<char*>(self) - 0x30);
    using OwnerFn = void* NFS_THISCALL(void*);
    using FindFn = void* NFS_THISCALL(void*, unsigned);
    using SearchFn = const char* NFS_REGPARM3(unsigned, unsigned);
    using PostFn = void NFS_THISCALL(void*, const char*, unsigned, unsigned,
                                     unsigned, unsigned, unsigned);
    float value;
    if (full) {
        value = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    } else {
        value = level;
        if (level > NFS_OBJ(sharedFloat0p99)) {
            value = NFS_OBJ(sharedFloat0p99);
        }
    }
    if (pursuit_board->field_40 == value) {
        return;
    }
    pursuit_board->field_40 = value;
    if (!(value >= NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return;
    }
    void* holder = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        holder = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0x0);
    }
    holder = ::nfs::Opaque(holder);
    void* const owner = Slot<OwnerFn>(holder, 0x20)(holder);
    void* const target =
        ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(owner, 0x4),
                                    CodeAddress(0x005650b0u));
    if (target == nullptr) {
        return;
    }
    const char* text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, 0x532b5186u);
    if (text == nullptr) {
        text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    Slot<PostFn>(target, 0x4)(target, text, 0, 0x9d73bc15u, 0, 0, 5);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595a40, nfs::frontend::SetLevel_595a40);
NFS_DIAGNOSTIC_CODE(0x00595a40, nfs::frontend::SetLevel_595a40);
