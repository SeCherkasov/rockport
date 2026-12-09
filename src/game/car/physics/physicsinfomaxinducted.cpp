#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Physics_Info_MaxInductedTorque, zPhysics.obj.

namespace nfs::car {
namespace {
// --- 0x0066C2D0 ------------------------------------------------------------



// 0x004AB2C0 and 0x0066B970 -- thiscall, twelve bytes of stack arguments,
// `ret 0xC`; each opens one of the two twenty-byte handles.
using OpenHandleFn = void NFS_THISCALL(void* handle, const void* value,
                                       int first, int second);

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments, `ret`.

// 0x0066C180 -- cdecl, four arguments, `ret`. The answer comes back in st(0)
// and the original rounds it through four bytes of its own stack before
// handing it on, so `float` is what it promises and not `long double`.
using BlendFn = float(void* first, void* second, void* subject, void* context);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0066C2D0 -- read the engine curve and the induction curve out of one
// collection and answer what the two of them come to together.
//
// cdecl, three arguments, `ret`; the answer is a float in st(0).
//
// 0xF1F5FBC7 is the hash of "engine" and 0xC92A0142 of "induction"
// (data/hash_names.txt). Neither lookup is allowed to fail: when the
// collection has no such value the original falls back on
// Attrib_DefaultValuePtr(0xC), the same fallback both times.
//
// The two handles are twenty bytes each and are opened by two different
// helpers -- 0x004AB2C0 for the engine, 0x0066B970 for the induction -- out of
// the forty-four bytes the original reserves, with the last four holding the
// answer between the blend and the two releases. They are released in the
// opposite order to the one they were opened in, which is what the try levels
// the original steps through describe and what a pair of C++ locals does.
//
// The SEH frame around them is unwind bookkeeping for those releases and is
// not reproduced; the module is built `-fno-exceptions`.
float Physics_Info_MaxInductedTorque(void* collection, void* subject,
                                       void* context) {
    const void* engine =
        ::nfs::attrib::GetValuePtr(collection, 0xf1f5fbc7u, 0);
    if (engine == nullptr) {
        engine = ::nfs::attrib::DefaultValuePtr(0xc);
    }
    unsigned char engine_handle[0x14];
    ::nfs::CodeAt<OpenHandleFn>(0x004ab2c0)(engine_handle, engine, 0, 0);

    const void* induction =
        ::nfs::attrib::GetValuePtr(collection, 0xc92a0142u, 0);
    if (induction == nullptr) {
        induction = ::nfs::attrib::DefaultValuePtr(0xc);
    }
    unsigned char induction_handle[0x14];
    ::nfs::CodeAt<OpenHandleFn>(0x0066b970)(induction_handle, induction, 0, 0);

    const float answer = ::nfs::CodeAt<BlendFn>(0x0066c180u)(
        engine_handle, induction_handle, subject, context);

    ::nfs::attrib::HandleRelease(
      reinterpret_cast<::nfs::attrib::CollectionHandle*>(induction_handle));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(engine_handle));
    return answer;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066c2d0, nfs::car::Physics_Info_MaxInductedTorque);
NFS_DIAGNOSTIC_CODE(0x0066c2d0, nfs::car::Physics_Info_MaxInductedTorque);
