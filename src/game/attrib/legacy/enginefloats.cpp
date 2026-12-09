// Two leaves that read a float out of an engine or tuning record.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00454810 Attrib_GetValuePtr -- thiscall, two stack arguments, `ret 0x8`.
// Ours since attrib/attrib.cpp, hence CodeAt.

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl, one argument, bare `ret`. Ours
// since attrib/defaults.cpp.
using DefaultValueFn = void*(unsigned width);

// 0x004AB2C0 -- thiscall, three stack arguments, `ret 0xC`, answers the
// handle. Ours since attrib/bind.cpp.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* source, unsigned third,
                                              void* fourth);

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments.
using ReleaseHandleFn = void NFS_THISCALL(CollectionHandle* handle);

// One attribute with the fallback both bodies write out.
void* Attribute(void* owner, unsigned key, int index, unsigned width) {
    void* value = static_cast<const CollectionHandle*>(owner)->ValuePointer(key, index);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(width);
    }
    return value;
}

// Read at the point of use, as the original reads it -- 0x00669C22,
// 0x00669C4D and 0x00669C5F all fetch the cell afresh.
float Zero() { return *::nfs::OpaqueAt<const float>(NFS_AT(sharedFloatZero)); }

}  // namespace

// 0x0066C560, cdecl with one stack argument, bare `ret`.
//
// The engine's red line: bind the engine record the owner names -- key
// 0xF1F5FBC7, "engine", a twelve-byte CollectionRef, so the fallback at
// 0x0066C577 is twelve wide -- and read the word at +0x58 of the record the
// handle stands on. That is the same field speedingear.cpp reads for the
// same record at 0x0066C80D.
//
// The word goes through a frame slot as an integer (0x0066C595) and comes
// back as a float (0x0066C5A1), so it is copied and not punned: the two types
// at one address are exactly what -O3 is allowed to reorder. The load is four
// bytes wide, so the answer is a float and not the full register stack.
//
// The slot is read AFTER the handle is released (0x0066C59C), which is why
// the word is taken out of the record first: releasing the handle may drop
// the record.
float EngineRedLine_66c560(void* owner) {
    void* const reference = Attribute(owner, 0xf1f5fbc7u, 0, 0xcu);

    CollectionHandle engine;
    ::nfs::CodeAt<BindFn>(0x004ab2c0u)(&engine, reference, 0u, nullptr);

    const unsigned word = At<unsigned>(reinterpret_cast<void*>(engine.base), 0x58u);
    float red_line = 0.0f;
    __builtin_memcpy(&red_line, &word, 4);

    ::nfs::Named<ReleaseHandleFn>(&::nfs::attrib::HandleRelease)(&engine);
    return red_line;
}

// 0x00669C00 -- the owner arrives in esi and nothing on the stack, so the
// body is a naked thunk: the caller at 0x006887F6 carries esi across from its
// own `mov ecx,esi` sites, and no C++ convention hands a register that way.
// Bare `ret`, and the answer is a four-byte load either way, so it is a float.
//
// Two elements of attribute 0x44F1273B -- the name table does not resolve the
// key -- and the answer is the first of them, but only while both are strictly
// above nought; otherwise nought itself.
//
// Both guards are `fcomp 0.0; fnstsw; test ah,0x41; jnp`. The mask takes C3
// and C0 and the branch goes by parity: "greater" leaves both clear and
// "unordered" sets both, so the two share the fall-through, while "less" and
// "equal" set one bit each and take the jump. In C++ that is `!(x <= 0)` --
// a not-a-number keeps walking, which `x > 0` would not do.
float FirstIfBothAbove_669c00Body(void* owner) {
    const float first = *static_cast<const float*>(
        Attribute(owner, 0x44f1273bu, 0, 4u));
    if (!(first <= Zero())) {
        const float second = *static_cast<const float*>(
            Attribute(owner, 0x44f1273bu, 1, 4u));
        if (!(second <= Zero())) {
            return first;
        }
    }
    return Zero();
}

NFS_TAKE_ESI_CDECL_R(0, float, FirstIfBothAbove_669c00,
                     ([[maybe_unused]] void* owner),
                     FirstIfBothAbove_669c00Body)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c560, nfs::attrib::EngineRedLine_66c560);
NFS_DIAGNOSTIC_CODE(0x0066c560, nfs::attrib::EngineRedLine_66c560);
NFS_BIND_CODE(0x00669c00, nfs::attrib::FirstIfBothAbove_669c00);
NFS_DIAGNOSTIC_CODE(0x00669c00, nfs::attrib::FirstIfBothAbove_669c00);
