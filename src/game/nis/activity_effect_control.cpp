#include "game/sim/cinematic_storage.h"
#include "game/nis/nisactivity.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}

namespace nfs::nis {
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

// 0x006EA6C0, 56 bytes, field_00[27] of the block at 0x008B0D60. thiscall, bare
// `ret`. The effect at +0x370 is told the tick at 0x009885D8 through slot
// +0x58, and then, read afresh with the tick, sent the event 0xA6A56EA1
// through slot +0x34.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL NISActivity::PulsePlayback(void* self) {
    // self is the subobject at +0x48; the object starts 0x48 below.
    auto* const activity = reinterpret_cast<::nfs::nis::NISActivity*>(
        static_cast<unsigned char*>(self) - 0x48);
    using TickFn = void NFS_THISCALL(void*, unsigned);
    using SendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                     unsigned);
    void* const effect = activity->field_3b8;
    if (effect == nullptr) {
        return;
    }
    Slot<TickFn>(effect, 0x58)(effect, Global<unsigned>(::nfs::sim::CinematicClockAddress()));
    void* const again = activity->field_3b8;
    Slot<SendFn>(again, 0x34)(again, 0xa6a56ea1u,
                              Global<unsigned>(::nfs::sim::CinematicClockAddress()), 0u, 2u);
}

// 0x006EA700, 46 bytes, field_00[28] of the block at 0x008B0D60. thiscall,
// `ret 0x4`. The effect at +0x370 is given the hash of the text (0x005CC240)
// through its slot +0x40. The slot is taken from the vtable before the
// hash is made and the object read afresh after it, as the original does.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL NISActivity::NamePlayback(void* self, const char* text) {
    // self is the subobject at +0x48; the object starts 0x48 below.
    auto* const activity = reinterpret_cast<::nfs::nis::NISActivity*>(
        static_cast<unsigned char*>(self) - 0x48);
    using HashFn = unsigned(const char*);
    using NameFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const effect = activity->field_3b8;
    if (effect == nullptr) {
        return;
    }
    NameFn* const name = Slot<NameFn>(effect, 0x40);
    const unsigned hash = ::nfs::Named<HashFn>(&::nfs::HashString)(text);
    name(activity->field_3b8, hash, 0u);
}

namespace {
NISActivity* ActivityFor(sim::CinematicInterface* receiver) {
    return reinterpret_cast<NISActivity*>(
        reinterpret_cast<unsigned char*>(receiver) - offsetof(NISActivity, firstInterface));
}
static_assert(offsetof(NISActivity, suppressPlayback) -
              offsetof(NISActivity, firstInterface) == 0x3bc);
}  // namespace

void NFS_THISCALL NISActivity::SuppressPlayback(sim::CinematicInterface* receiver) {
    ActivityFor(receiver)->suppressPlayback = 1;
}

void NFS_THISCALL NISActivity::AllowPlayback(sim::CinematicInterface* receiver) {
    ActivityFor(receiver)->suppressPlayback = 0;
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x006ea6c0, nfs::nis::NISActivity::PulsePlayback);
NFS_DIAGNOSTIC_CODE(0x006ea6c0, nfs::nis::NISActivity::PulsePlayback);
NFS_BIND_CODE(0x006ea700, nfs::nis::NISActivity::NamePlayback);
NFS_DIAGNOSTIC_CODE(0x006ea700, nfs::nis::NISActivity::NamePlayback);

namespace nfs::nis {
const char* NISActivity::NativeTypeName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_00893AD0));
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006fd1f0, nfs::nis::NISActivity::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x006fd1f0, nfs::nis::NISActivity::NativeTypeName);

NFS_BIND_CODE(0x006ea730, nfs::nis::NISActivity::SuppressPlayback);
NFS_DIAGNOSTIC_CODE(0x006ea730, nfs::nis::NISActivity::SuppressPlayback);

NFS_BIND_CODE(0x006ea740, nfs::nis::NISActivity::AllowPlayback);
NFS_DIAGNOSTIC_CODE(0x006ea740, nfs::nis::NISActivity::AllowPlayback);
