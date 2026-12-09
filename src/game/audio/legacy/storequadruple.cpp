#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/legacy/cstate_base.h"
#include "game/audio/original_data/objects.h"

namespace nfs::sweep24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `mov eax,[ecx]; call [eax+off]` -- the slot at a byte offset into the
// object's table, spelled the way the disassembler spells it.
template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    unsigned char* table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x004D5CE0

// Four words filed into one of two blocks of globals by a selector, and
// nowhere at all for any other selector.
void StoreQuadruple_4d5ce0(unsigned along, unsigned across, unsigned through,
                           unsigned last, int which) {
    if (which == 1) {
        NFS_OBJ(bss_009145E4) = last;
        NFS_OBJ(bss_009145D8) = along;
        NFS_OBJ(bss_009145DC) = across;
        NFS_OBJ(bss_009145E0) = through;
        return;
    }
    if (which == 2) {
        NFS_OBJ(bss_009145F4) = last;
        NFS_OBJ(bss_009145E8) = along;
        NFS_OBJ(bss_009145EC) = across;
        NFS_OBJ(bss_009145F0) = through;
    }
}
namespace {

// The 0x40-byte block every node of the two lists below hangs on to. The
// original clears it with sixteen stores in a row; a loop here would become a
// call to memset, and the original makes no call there.
void ClearBlock(void* block) {
    At<unsigned>(block, 0x00) = 0;
    At<unsigned>(block, 0x04) = 0;
    At<unsigned>(block, 0x08) = 0;
    At<unsigned>(block, 0x0c) = 0;
    At<unsigned>(block, 0x10) = 0;
    At<unsigned>(block, 0x14) = 0;
    At<unsigned>(block, 0x18) = 0;
    At<unsigned>(block, 0x1c) = 0;
    At<unsigned>(block, 0x20) = 0;
    At<unsigned>(block, 0x24) = 0;
    At<unsigned>(block, 0x28) = 0;
    At<unsigned>(block, 0x2c) = 0;
    At<unsigned>(block, 0x30) = 0;
    At<unsigned>(block, 0x34) = 0;
    At<unsigned>(block, 0x38) = 0;
    At<unsigned>(block, 0x3c) = 0;
}

}  // namespace

// --------------------------------------------------------------- 0x004D8EF0

// Both chains of the object -- the one at +0x24 and the one at +0x20, linked
// through +0x04 -- walked and emptied: each node's two blocks cleared and then
// forgotten. The two walks are the same walk except for the order in which the
// two pointers are dropped, and that order is kept.
void NFS_THISCALL CSTATE_Base_DisconnectMixMap(void* self) {
    auto* const base = static_cast<::nfs::audio::CSTATE_Base*>(self);
    for (void* node = base->field_24; node != nullptr;
         node = At<void*>(node, 0x4)) {
        void* across = At<void*>(node, 0x10);
        if (across != nullptr) {
            ClearBlock(across);
        }
        void* along = At<void*>(node, 0xc);
        if (along != nullptr) {
            ClearBlock(along);
        }
        At<void*>(node, 0xc) = nullptr;
        At<void*>(node, 0x10) = nullptr;
    }
    for (void* node = base->field_20; node != nullptr;
         node = At<void*>(node, 0x4)) {
        void* across = At<void*>(node, 0x10);
        if (across != nullptr) {
            ClearBlock(across);
        }
        void* along = At<void*>(node, 0xc);
        if (along != nullptr) {
            ClearBlock(along);
        }
        At<void*>(node, 0x10) = nullptr;
        At<void*>(node, 0xc) = nullptr;
    }
}

// --------------------------------------------------------------- 0x004D9010

// The same two chains given defaults where they have none: the block at
// ds:0x00914380 for the empty +0x0C and the one at ds:0x009143C0 for the empty
// +0x10, and the flag at ds:0x009143FC raised whenever the second default is
// handed out.
void NFS_THISCALL CSTATE_Base_SafeConnectOrphanObjects(void* self) {
    auto* const base = static_cast<::nfs::audio::CSTATE_Base*>(self);
    for (void* node = base->field_24; node != nullptr;
         node = At<void*>(node, 0x4)) {
        if (At<void*>(node, 0xc) == nullptr) {
            At<void*>(node, 0xc) = reinterpret_cast<void*>(NFS_AT_INT(bss_0091436C, 0x14));
        }
        if (At<void*>(node, 0x10) == nullptr) {
            At<void*>(node, 0x10) = reinterpret_cast<void*>(NFS_AT_INT(bss_0091436C, 0x54));
            Global<int>(NFS_AT(bss_009143FC)) = 1;
        }
    }
    for (void* node = base->field_20; node != nullptr;
         node = At<void*>(node, 0x4)) {
        if (At<void*>(node, 0xc) == nullptr) {
            At<void*>(node, 0xc) = reinterpret_cast<void*>(NFS_AT_INT(bss_0091436C, 0x14));
        }
        if (At<void*>(node, 0x10) == nullptr) {
            At<void*>(node, 0x10) = reinterpret_cast<void*>(NFS_AT_INT(bss_0091436C, 0x54));
            Global<int>(NFS_AT(bss_009143FC)) = 1;
        }
    }
}

// --------------------------------------------------------------- 0x004DAA90

// A record filed by its kind: one, eleven and twelve.


// --------------------------------------------------------------- 0x004DACF0

// A number translated by a jump table of nine entries. Five and six both land
// on the default, which is also where anything above eight lands; the guard is
// unsigned, so a negative one takes the default too.


}  // namespace nfs::sweep24

NFS_BIND_CODE(0x004d5ce0, nfs::sweep24::StoreQuadruple_4d5ce0);
NFS_DIAGNOSTIC_CODE(0x004d5ce0, nfs::sweep24::StoreQuadruple_4d5ce0);
NFS_BIND_CODE(0x004d8ef0, nfs::sweep24::CSTATE_Base_DisconnectMixMap);
NFS_DIAGNOSTIC_CODE(0x004d8ef0, nfs::sweep24::CSTATE_Base_DisconnectMixMap);
NFS_BIND_CODE(0x004d9010, nfs::sweep24::CSTATE_Base_SafeConnectOrphanObjects);
NFS_DIAGNOSTIC_CODE(0x004d9010, nfs::sweep24::CSTATE_Base_SafeConnectOrphanObjects);
