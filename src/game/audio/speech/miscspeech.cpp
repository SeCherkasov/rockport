#include "game/audio/speech/current_sound_ai.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib



// MiscSpeech, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using ::nfs::attrib::CollectionHandle;

}  // namespace

// ---------------------------------------------------------------------------
// 0x007050D0, 242 bytes (MiscSpeech::IsVehicleTypeOK in the reference
// map). cdecl, bare `ret`. With no pursuit record at 0x00993CC8 the answer
// is false. Otherwise a copy of its vehicle handle (+0x168,
// Attrib::Gen::pvehicle::pvehicle, 0x00403C30) is asked: a class word
// (+0x40 of the data) of 0 or 0x800000 answers false. The copy then climbs
// its collection's parents (Attrib::GetCollectionParent, 0x00452920, and
// 0x0045A760) until it reaches 0xEEC2271A; meeting 0xDF9C02AC, 0xA9811B93
// or 0x230EB710 on the way answers false, and reaching the top true.
bool IsVehicleTypeOK_7050d0() {
    void* const pursuit = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (pursuit == nullptr) {
        return false;
    }
    using CollectionFn = unsigned NFS_THISCALL(CollectionHandle* self);
    using ParentFn = void*(void* collection);
    using SetFn = void NFS_THISCALL(CollectionHandle* self, void* collection);
    using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);
    CollectionHandle work;
    CollectionHandle::CopyPhysicsVehicle(
        &work, reinterpret_cast<const CollectionHandle*>(static_cast<unsigned char*>(pursuit) + 0x168));
    const unsigned kind =
        At<unsigned>(reinterpret_cast<void*>(work.base), 0x40);
    bool ok = kind != 0u && kind != 0x800000u;
    auto collection = [&work] {
        return ::nfs::Named<CollectionFn>(&::nfs::attrib::HandleGetCollectionKey)(&work);
    };
    if (ok) {
        while (collection() != 0xeec2271au) {
            if (collection() == 0xdf9c02acu ||
                collection() == 0xa9811b93u ||
                collection() == 0x230eb710u) {
                ok = false;
                break;
            }
            ::nfs::CodeAt<SetFn>(0x0045a760u)(
                &work, ::nfs::CodeAt<ParentFn>(0x00452920u)(work.collection));
        }
    }
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&work);
    return ok;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007050d0, nfs::audio::IsVehicleTypeOK_7050d0);
NFS_DIAGNOSTIC_CODE(0x007050d0, nfs::audio::IsVehicleTypeOK_7050d0);
