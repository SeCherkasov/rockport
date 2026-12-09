#include "game/car/legacy/class_008a94f8.h"
#include "game/memory/legacy/memory.h"

#include "core/hook.h"

// SetAvoidable, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0 of the avoidable -- thiscall, one word: scalar deleting
// destructor.
using DeleteAvoidableFn = Class_008A94F8* NFS_THISCALL(Class_008A94F8*, unsigned);

}  // namespace

// 0x00672220, 151 bytes. Make the avoidable at +0xE0 match the wanted
// byte: nothing when presence already equals it (the byte is compared
// whole against 0/1); zero deletes it, anything else builds a new 0x1C
// block from gFastMem. thiscall, `ret 0x4`; the EH frame only guards the
// allocation.
void NFS_THISCALL SetAvoidable_672220(void* self, unsigned char wanted) {
    auto*& current = At<Class_008A94F8*>(self, 0xE0);
    const unsigned char present = current != nullptr ? 1 : 0;
    if (present == wanted) {
        return;
    }
    if (wanted == 0) {
        if (current != nullptr) {
            Slot<DeleteAvoidableFn>(current, 0x0)(current, 1u);
        }
        current = nullptr;
        return;
    }
    auto* const block = static_cast<Class_008A94F8*>(
        memory::FastMemAlloc(&memory::FastMem::Global(), sizeof(Class_008A94F8), nullptr));
    if (block != nullptr) {
        block->Initialize(self);
    }
    current = block;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00672220, nfs::car::SetAvoidable_672220);
NFS_DIAGNOSTIC_CODE(0x00672220, nfs::car::SetAvoidable_672220);
