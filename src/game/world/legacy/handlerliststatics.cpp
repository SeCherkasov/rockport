#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Static initialisers that push handler records onto the list at
// 0x00913BE4 (key at +0, handler at +4, next at +8; walked by 0x00779430
// in world/world2helpers3.cpp).

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008856A0, 21 bytes. The record 0x008EEAEC goes to the head of the
// list: its next (+8, 0x008EEAF4) takes the old head. Cdecl, bare `ret`.
void Initialise_8856a0() {
    Global<unsigned>(NFS_AT(data_008EEAF4)) = Global<unsigned>(NFS_AT(bss_00913BE4));
    Global<unsigned>(NFS_AT(bss_00913BE4)) = NFS_AT(data_008EEADC, 0x10);
}

// 0x008856C0, 21 bytes. The same for the record 0x008EEAF8 (next at
// 0x008EEB00). Cdecl, bare `ret`.
void Initialise_8856c0() {
    NFS_OBJ(data_008EEB00) = Global<unsigned>(NFS_AT(bss_00913BE4));
    Global<unsigned>(NFS_AT(bss_00913BE4)) = NFS_AT(data_008EEAF4, 0x4);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x008856a0, nfs::world::Initialise_8856a0);
NFS_DIAGNOSTIC_CODE(0x008856a0, nfs::world::Initialise_8856a0);
NFS_BIND_CODE(0x008856c0, nfs::world::Initialise_8856c0);
NFS_DIAGNOSTIC_CODE(0x008856c0, nfs::world::Initialise_8856c0);
