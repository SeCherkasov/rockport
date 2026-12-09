#include "game/frontend/screens/session_search_screen.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep48 {
}  // namespace nfs::sweep48



// CreateFindSession, zFe2.obj.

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

}  // namespace

// 0x005709F0, 108 bytes. Find-session factory, by state word +0x180 of the
// object held at 0x91cf90: states 2 and 3 clear the state and hand
// 0x55bf70 the argument and a pointer to a local holding the old state
// (0x00570A20, 0x00570A48); any other state answers null. Cdecl, bare ret.
void* CreateFindSession_5709f0(void* argument) {
    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    const int state = At<int>(owner, 0x180);
    if (state == 2) {
        At<int>(owner, 0x180) = 0;
        unsigned kind = 2;
        return SessionSearchScreen::Create(argument, &kind);
    }
    if (state == 3) {
        At<int>(owner, 0x180) = 0;
        unsigned kind = 3;
        return SessionSearchScreen::Create(argument, &kind);
    }
    return nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005709f0, nfs::frontend::CreateFindSession_5709f0);
NFS_DIAGNOSTIC_CODE(0x005709f0, nfs::frontend::CreateFindSession_5709f0);
