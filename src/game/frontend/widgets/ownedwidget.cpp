#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b7580.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// The widget with vtable 0x008B7580 on the base of 0x005881C0 (vtable
// 0x0089C22C) that owns an object at +0x18; its destructor 0x007AA450 is
// in frontend/answer.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005881C0: thiscall, `ret 0x8`; the base constructor (hash, word).
using Base7aa400Fn = void* NFS_THISCALL(void* self, unsigned hash,
                                        unsigned word);

// 0x007AA400, 41 bytes. Constructor: the base takes 0xC6AFDD7E and 0; the
// first word lands at +0x18, vtable 0x008B7580 goes in and the second
// word lands at +0x1C. Thiscall, `ret 0x8`.
void* NFS_THISCALL Construct_7aa400(void* self, void* owned,
                                    unsigned word) {
    auto* const obj = static_cast<::nfs::frontend::Class_008B7580*>(self);
    ::nfs::CodeAt<Base7aa400Fn>(0x005881c0u)(self, 0xc6afdd7eu, 0u);
    obj->field_18 = owned;
    obj->field_0 = NFS_AT(rdata_008B7518, 0x68);
    obj->field_1c = word;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa400, nfs::frontend::Construct_7aa400);
NFS_DIAGNOSTIC_CODE(0x007aa400, nfs::frontend::Construct_7aa400);
