#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
float PeakSampleAndCursor_66c3a0(void* source, float* cursor);
}  // namespace nfs::attrib



// Bodies of zPhysics.obj that have no file of their own yet.

namespace nfs::attrib {
namespace {// 0x0045A430 Attrib::Instance::~Instance -- thiscall, bare `ret`.

}  // namespace

namespace {
// 0x006269B0 Attrib::DefaultDataArea -- cdecl, one word.

}  // namespace

namespace {

// 0x004AB2C0 Attrib::Gen::engine::engine and 0x004AB5D0 (the same shape
// for another class) -- thiscall, `ret 0xc`.
using Bind66c4c0Fn = void* NFS_THISCALL(void* self, const void* key,
                                        unsigned second, void* third);
// 0x0066C3A0 Physics::Info::MaxTorque -- cdecl, two words.
using Peak66c4c0Fn = float(void* engine, float* cursor);

}  // namespace

// 0x0066C4C0, 129 bytes. Peak torque of an instance's engine (attribute
// 0xF1F5FBC7, 12 default bytes): bind the engine, ask MaxTorque with the
// caller's cursor and release it. The answer is stored as a float before
// the release and reloaded. cdecl, two words; the EH frame only guards
// the instance.
float Torque_66c4c0(void* instance, float* cursor) {
    const unsigned* key = static_cast<const unsigned*>(
        static_cast<const CollectionHandle*>(instance)->ValuePointer(0xF1F5FBC7u, 0u));
    if (key == nullptr) {
        key = static_cast<const unsigned*>(DefaultValuePtr(0xCu));
    }
    alignas(4) unsigned char engine[0x14];
    void* const bound =
        ::nfs::CodeAt<Bind66c4c0Fn>(0x004AB2C0u)(engine, key, 0u, nullptr);
    volatile float peak =
        ::nfs::Named<Peak66c4c0Fn>(&::nfs::attrib::PeakSampleAndCursor_66c3a0)(bound, cursor);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(engine));
    return peak;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c4c0, nfs::attrib::Torque_66c4c0);
NFS_DIAGNOSTIC_CODE(0x0066c4c0, nfs::attrib::Torque_66c4c0);
