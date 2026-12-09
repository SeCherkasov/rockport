#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/csis_class.h"
#include "game/audio/original_data/objects.h"

// 0x00830EAB -- thiscall, plain `ret`, nothing on the stack. One reference
// given back; when it was the last one, the object is handed to whoever owns
// the memory it lives in.
//
// The body ends at 0x00830ED0, thirty-eight bytes in, and the database draws
// it sixty-six bytes wide. What follows the `ret` there is three more bodies
// of its own -- 0x00830ED1 and 0x00830ED6 are `mov eax,[esp+8]; ret` and
// 0x00830EDB reads 0x009C29D4 -- packed tight against it, which is what MSVC
// does above 0x00700000. A size of 0x26 belongs in data/symbols.txt for this
// address; without it `make stat` credits us twenty-eight bytes we did not
// write.
//
// The count sits at +0x4 and the test is on what the decrement leaves, not on
// what was there before (`dec DWORD PTR [ecx+0x4]` and then `jne`).
//
// Both arms hand the same two words over -- the object and a nought -- and
// MSVC pushed them once, at 0x00830EB7, before choosing which arm to take.
// The arms differ only in whom they ask: the owner at 0x009C29D8 through its
// slot 2 when it is there, and the one at 0x009C29D4 through its slot 1 when
// it is not. Both are reached by a second dereference and so take the owner in
// ecx, and both take their two words off the stack themselves, since neither
// call is followed by anything but `ret`.
//
// Nothing is answered: on the path where the count is still above nought the
// original never writes eax at all.

namespace nfs::audio {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

using GiveBackFn = void NFS_THISCALL(void* self, void* block, int kind);

template <class Fn>
inline Fn* Slot(void* object, unsigned index) {
    return (*reinterpret_cast<Fn* const* const*>(object))[index];
}

}  // namespace

void NFS_THISCALL ReleaseOneReference(void* self) {
    auto* const obj = static_cast<Csis_Class*>(self);
    if (--obj->field_4 != 0) {
        return;
    }

    void* const owner = Global<void*>(NFS_AT(bss_009C29D8));
    if (owner != nullptr) {
        Slot<GiveBackFn>(owner, 2)(owner, self, 0);
        return;
    }

    void* const spare = Global<void*>(NFS_AT(bss_009C29D4));
    Slot<GiveBackFn>(spare, 1)(spare, self, 0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830eab, nfs::audio::ReleaseOneReference);
NFS_DIAGNOSTIC_CODE(0x00830eab, nfs::audio::ReleaseOneReference);
