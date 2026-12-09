#pragma once

#include "core/original.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::frontend {

// Read the original incoming flag after the screen's destructor. Native
// callers expect the original object in EAX and the flag word popped.
template<class Screen, auto Destroy>
__attribute__((naked, noipa)) Screen* NFS_THISCALL DeleteAfterScreenDestruction(Screen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(Destroy, &memory::runtime::ReleaseUnspecified);
}

// The typed factory borrows the argument cell through construction; callers
// supply one cdecl argument and get the allocated screen pointer in EAX.
template<class Screen>
Screen* CreateScreenFromArgumentCell(void* setup) {
    return Screen::Create(setup);
}

}  // namespace nfs::frontend
