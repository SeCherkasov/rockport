#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// ReadEngineField, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0066C5C0, 72 bytes. The engine field +0x5C of the argument's engine
// record: attribute 0xF1F5FBC7 (GetAttributePointer 0x00454810, thiscall,
// `ret 0x8`; DefaultDataArea 0x006269B0, cdecl, 12 bytes, when absent)
// binds a local 0x14-byte engine instance (0x004AB2C0, thiscall,
// `ret 0xc`), the word is read from its layout (+0x8), the instance is
// released (~Instance 0x0045A430, thiscall) and the word is loaded as a
// float. Cdecl, `ret`.
using Engine66c5c0DefaultFn = void*(unsigned size);
using Engine66c5c0BindFn = void* NFS_THISCALL(void* self, void* source,
                                              unsigned index, void* owner);

float ReadEngineField_66c5c0(void* owner) {
    void* spec = ::nfs::attrib::GetValuePtr(
        owner, 0xf1f5fbc7u, 0);
    if (spec == nullptr) {
        spec = ::nfs::Named<Engine66c5c0DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0xc);
    }
    alignas(4) unsigned char engine[0x14];
    void* const bound =
        CodeAt<Engine66c5c0BindFn>(0x004ab2c0u)(engine, spec, 0, nullptr);
    const unsigned word = At<unsigned>(At<void*>(bound, 0x8), 0x5c);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(engine));
    return __builtin_bit_cast(float, word);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066c5c0, nfs::car::ReadEngineField_66c5c0);
NFS_DIAGNOSTIC_CODE(0x0066c5c0, nfs::car::ReadEngineField_66c5c0);
