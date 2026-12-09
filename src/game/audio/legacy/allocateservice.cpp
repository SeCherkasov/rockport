#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"




// Bodies of EA library unit 22 that have no file of their own yet.

namespace nfs::audio {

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

// 0x00831586, 38 bytes. Allocates through the spare allocator whose
// pointer lives at 0x009C29D4: its slot 0 (thiscall) gets the size and an
// empty three-word note chain on the stack. The second and third words are
// not read. stdcall, ret 0xC.
struct Note831586 {
    unsigned tag;
    unsigned value;
    Note831586* next;
};
using Alloc831586Fn = void* NFS_THISCALL(void* allocator, unsigned size,
                                         Note831586* note);

void* NFS_STDCALL Allocate_831586(unsigned size, unsigned, unsigned) {
    void* const allocator = NFS_OBJ(bss_009C29D4);
    Note831586 note;
    note.tag = 0;
    note.value = 0;
    note.next = nullptr;
    return Slot<Alloc831586Fn>(allocator, 0x0)(allocator, size, &note);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831586, nfs::audio::Allocate_831586);
NFS_DIAGNOSTIC_CODE(0x00831586, nfs::audio::Allocate_831586);
