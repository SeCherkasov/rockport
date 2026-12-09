#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/thread/cooperative_timers.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL DrainLocked_794860(void* self);
void NFS_THISCALL StorePair_78bad0(void* self, unsigned first, unsigned second);
}  // namespace nfs::net
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}  // namespace nfs::sweep17



// Complete, Construct, Destroy, Publish and others, zFe.obj.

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



}  // namespace nfs::frontend

namespace nfs::sweep48 {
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


}  // namespace nfs::sweep48

namespace nfs::sweep48 {
namespace {
unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using OperatorDeleteFn = int (void* block);

inline void Delete(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00559E40 -- publish one record and drop the block at +0x30 of
// ds:0x0091CB20. 0x0054FB00 takes five arguments on the stack: the record
// itself, the word at +0x800 and the three buffers at +0x804, +0x904, +0xA04.
//
// It is a thiscall, and the object is ours. 0x0054FB00 opens on `mov esi,ecx`
// and works out of esi from there -- `mov ecx,esi` before each of its own four
// calls, `mov [esi+0x70],ebx`, `cmp [esi+0x74],bl`. The original of this
// function never writes ecx at all: it arrives with `this` there (0x00559F1B
// does `mov ecx,edi; call 0x559E40`, and 0x0056372D the same) and hands it on
// untouched. Declared stdcall, we called 0x0054FB00 with whatever GCC had left
// in ecx.
// ---------------------------------------------------------------------
void NFS_THISCALL Publish_559e40(void* self, void* record) {
    static_cast<::nfs::frontend::MemoryCardDialogScreen*>(self)->ApplyDialogMode(record,
                                             At<unsigned>(record, 0x800),
                                             Bytes(record, 0x804),
                                             Bytes(record, 0x904),
                                             Bytes(record, 0xa04));

    void* owner = NFS_OBJ(bss_0091CB20, .field_00);
    void* block = At<void*>(owner, 0x30);
    if (block != nullptr) {
        Delete(block);
        At<void*>(owner, 0x30) = nullptr;
    }
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00559e40, nfs::sweep48::Publish_559e40);
NFS_DIAGNOSTIC_CODE(0x00559e40, nfs::sweep48::Publish_559e40);
