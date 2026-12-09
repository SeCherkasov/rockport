#include "game/frontend/save/memory_card_keyboard_screen.h"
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
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00561090, 151 bytes. Factory of the memory-card main menu: 0x88 bytes
// (0x00652AD0), base 0x005273D0 with the argument, +0x60 = 1, +0x68..+0x78
// cleared, the ring at +0x7C made empty, byte +0x84 cleared, vtable
// 0x0089EDD0; slot +0xC is called on the result even when the allocation
// failed (0x00561103), as the original does. Cdecl, `ret`, answers it.
using Create561090PlainFn = void NFS_THISCALL(void* self);

void* Create_561090(void* data) {
    void* menu = ::nfs::memory::runtime::Allocate(0x88);
    if (menu != nullptr) {
        static_cast<MemoryCardKeyboardScreen*>(menu)->Initialize(data);
        unsigned char* const at = static_cast<unsigned char*>(menu);
        At<unsigned>(menu, 0x60) = 1;
        At<unsigned char>(menu, 0x68) = 0;
        At<unsigned>(menu, 0x6c) = 0;
        At<unsigned>(menu, 0x70) = 0;
        At<unsigned char>(menu, 0x74) = 0;
        At<unsigned char>(menu, 0x75) = 0;
        At<unsigned char>(menu, 0x76) = 0;
        At<unsigned>(menu, 0x78) = 0;
        At<void*>(menu, 0x7c) = at + 0x7c;
        At<void*>(menu, 0x80) = at + 0x7c;
        At<unsigned char>(menu, 0x84) = 0;
        At<unsigned>(menu, 0x0) = NFS_AT(rdata_0089EDD0);
    } else {
        // The null is proven by the branch: keep the read the original does.
        menu = ::nfs::Opaque(menu);
    }
    Slot<Create561090PlainFn>(menu, 0xc)(menu);
    return menu;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00561090, nfs::frontend::Create_561090);
NFS_DIAGNOSTIC_CODE(0x00561090, nfs::frontend::Create_561090);
