#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using TakeFn = void NFS_THISCALL(void* self, int value);

// The first player's interface `key`: the player list at 0x0092D87C (count
// at 0x0092D884) gives its first entry -- none when empty, and the
// original calls through that null all the same -- whose slot +0x04
// answers an object; its list (+0x04) is searched for `key`
// (UTL::COM::Object::_IList::Find, 0x005D59F0, thiscall, `ret 0x4`).
void* FirstPlayerInterface(unsigned key) {
    void* const entry =
        *reinterpret_cast<const unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u
            ? **reinterpret_cast<void** const*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
            : nullptr;
    void* const player = ::nfs::Opaque(entry);
    using ObjectFn = void* NFS_THISCALL(void* self);
    using FindFn = void* NFS_THISCALL(void* list, unsigned key);
    void* const object = Slot<ObjectFn>(player, 0x4)(player);
    return ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4), key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070AD40, 124 bytes. thiscall, bare `ret`; called from 0x0071EA00.
// The first player's interface 0x004037E0 is looked up. With the object at
// 0x0092C67C present, 0x0090D5EC clear, the interface found and +0x194 set:
// bit 8 of +0x54 is raised, the interface's slot +0x58 gets the word the
// attribute 0x0E823327 of our handle at +0x190 holds (0x006FEA20,
// thiscall), and the object's slot +0x2C gets 0.
void NFS_THISCALL Apply_70ad40(void* self) {
    void* const found = FirstPlayerInterface(CodeAddress(0x004037e0u));
    void* const target = *reinterpret_cast<void* const*>(NFS_AT(bss_0092C67C));
    if (target == nullptr ||
        *reinterpret_cast<const unsigned*>(::nfs::ai::PursuitDisabledWordAddress()) != 0u ||
        found == nullptr || At<unsigned>(self, 0x194) == 0u) {
        return;
    }
    At<unsigned>(self, 0x54) |= 0x100u;
    using ValueFn = const unsigned* NFS_THISCALL(void* handle);
    using SetFn = void NFS_THISCALL(void* self, unsigned value);
    const unsigned value = *::nfs::CodeAt<ValueFn>(0x006fea20u)(
        static_cast<unsigned char*>(self) + 0x190);
    Slot<SetFn>(found, 0x58)(found, value);
    Slot<TakeFn>(target, 0x2c)(target, 0);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0070ad40, nfs::audio::Apply_70ad40);
NFS_DIAGNOSTIC_CODE(0x0070ad40, nfs::audio::Apply_70ad40);
