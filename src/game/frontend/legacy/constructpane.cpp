#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// ConstructPane, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x0054F770 initializes the remaining list-pane specialization.
// The answer is this; +0x7C is an empty circular list.
template <auto Vtable>
void* NFS_THISCALL ConstructPane(void* self, void* argument) {
    static_cast<::nfs::frontend::MemoryCardKeyboardScreen*>(self)->Initialize(argument);
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x60) = 1;
    At<unsigned char>(self, 0x68) = 0;
    At<unsigned>(self, 0x6c) = 0;
    At<unsigned>(self, 0x70) = 0;
    At<unsigned char>(self, 0x74) = 0;
    At<unsigned char>(self, 0x75) = 0;
    At<unsigned char>(self, 0x76) = 0;
    At<unsigned>(self, 0x78) = 0;
    void** links = reinterpret_cast<void**>(Bytes(self, 0x7c));
    links[0] = links;
    links[1] = links;
    At<unsigned char>(self, 0x84) = 0;
    return self;
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054f770, nfs::sweep48::ConstructPane<NFS_COPY_LOCATION(rdata_0089EA94, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0054f770, nfs::sweep48::ConstructPane<NFS_COPY_LOCATION(rdata_0089EA94, 0x14)>);
