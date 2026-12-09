// 0x0058A5F0 -- one byte of a keyed record measured against one byte of the
// session object.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/flow/availability_override.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

// 0x0045A430 Attrib_HandleRelease -- thiscall, no stack arguments. Ours.
using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);

}  // namespace

// 0x0058A5F0, cdecl with two stack arguments, bare `ret`, the answer in al.
//
// The first argument is read by nothing on any path -- the only frame slot
// the body touches is [esp+0x28], which is the second -- and the caller at
// 0x0058AA2C pushes its own flag word into it all the same.
//
// The identifier is looked up in the table, the collection its entry names is
// bound, and the byte at +0x59 of the record the handle stands on is measured
// against the byte at +0xB0 of the session object: the answer is one when the
// record reaches it. The flag byte at 0x00926124 -- taken before the bind,
// because the bind may write it -- is folded in on top, so a session with
// that byte up answers one whatever the record says.
//
// An identifier the table does not hold leaves the original reading the key
// at address 4: the index is zeroed at 0x0058A624 and the entry pointer with
// it. The barrier keeps that dereference where the original put it instead of
// letting -O3 fold the branch it is proven by.
unsigned char CompareRecordByte_58a5f0([[maybe_unused]] unsigned unused,
                                       unsigned identifier) {
    const auto* const table = UserProfile::CarDatabaseAt(
        frontend::cFrontendDatabase::Current()->userProfile);
    const auto shortcut =
        static_cast<const volatile unsigned char&>(::nfs::frontend::ContentAvailabilityOverride::Byte());
    const auto* const record =
        ::nfs::Opaque(frontend::FEPlayerCarDB::LookupRecord(table, identifier));
    const unsigned key = record->unk_04;

    CollectionHandle handle;
    CollectionHandle::BindFrontend(&handle, key);

    const unsigned char wanted = frontend::cFrontendDatabase::Current()->userProfile->career.field_8;
    const unsigned char held = reinterpret_cast<const unsigned char*>(handle.base)[0x59];
    const unsigned char reached = held >= wanted ? 1u : 0u;

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return static_cast<unsigned char>(reached | shortcut);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0058a5f0, nfs::attrib::CompareRecordByte_58a5f0);
NFS_DIAGNOSTIC_CODE(0x0058a5f0, nfs::attrib::CompareRecordByte_58a5f0);
