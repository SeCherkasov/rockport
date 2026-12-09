#include "game/audio/state/sound_dispatch_tables.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/containers/linked_list.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ListIncsize(void* self, unsigned count);
}  // namespace nfs::stl



// Adds entries to ProximitySoundStateManager's list at +0x1C.
// Reset_4fa050 calls it four times.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00652AD0: the linker thunk in front of the allocator, cdecl, one word.
// 0x004EAFF0: the member constructor, thiscall, bare `ret`.
using Member4f9f90Fn = void NFS_THISCALL(void* member);
// 0x004F8F40 (stl/listincsize.cpp): thiscall, one word, `ret 4`.
using Incsize4f9f90Fn = void NFS_THISCALL(void* list, unsigned count);

// 0x004F9F90, 179 bytes. A 0x30-byte entry is allocated (0x00652AD0); when
// that succeeds its member at +0x4 is constructed (0x004EAFF0), vtable
// 0x008992E4 set and the four words stored at +0x10, +0x14, +0x18 and
// +0x20. The entry, or null, is appended to the list at +0x1C: a node
// before the head (0x004EAF90), the size grown by one (0x004F8F40), and the
// node linked in. The aligned frame holds nothing that needs the
// alignment, and the EH frame only unwinds. Thiscall, four words,
// `ret 0x10`.
void NFS_THISCALL AddEntry_4f9f90(void* self, unsigned first,
                                  unsigned second, unsigned third,
                                  unsigned fourth) {
    void* entry = ::nfs::memory::runtime::Allocate(0x30);
    if (entry != nullptr) {
        ::nfs::CodeAt<Member4f9f90Fn>(0x004eaff0u)(
            static_cast<unsigned char*>(entry) + 0x4);
        At<unsigned>(entry, 0x0) = ::nfs::audio::kProximitySourceEntryDispatch.Address();
        At<unsigned>(entry, 0x10) = first;
        At<unsigned>(entry, 0x14) = second;
        At<unsigned>(entry, 0x18) = third;
        At<unsigned>(entry, 0x20) = fourth;
    }
    void* const list = static_cast<unsigned char*>(self) + 0x1c;
    void* const head = At<void*>(list, 0x4);
    void* const node = ::nfs::containers::NodeList::CreateValueNode(
        head, At<void*>(head, 0x4), &entry);
    ::nfs::Named<Incsize4f9f90Fn>(&::nfs::stl::ListIncsize)(list, 1);
    At<void*>(head, 0x4) = node;
    At<void*>(At<void*>(node, 0x4), 0x0) = node;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004f9f90, nfs::render::AddEntry_4f9f90);
NFS_DIAGNOSTIC_CODE(0x004f9f90, nfs::render::AddEntry_4f9f90);
