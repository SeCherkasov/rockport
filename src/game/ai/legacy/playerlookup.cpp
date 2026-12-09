#include "game/sim/interface_index_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// A walk over the object list behind the pair of globals 0x0092D87C (the
// first element) and 0x0092D884 (the count), the pair
// ai/aiactiontrafficonbehavior.cpp names. Belongs next to that file.
// No caller in the image.

namespace nfs::ai {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Slot 0x2C of a listed object: thiscall, no words, answers a word.
using Slot471a00Fn = void* NFS_THISCALL(void* self);

// 0x00471A00, 64 bytes. The wanted value in ebx, read unwritten, nothing
// on the stack. The first listed object whose slot 0x2C answers it is the
// answer, null when none does; the end of the list is recomputed from both
// globals after every miss. cdecl, bare `ret`.
void* FindByAnswerBody_471a00(void* wanted) {
    void** cursor = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    if (cursor == Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) + Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset))) {
        return nullptr;
    }
    do {
        void* const object = *cursor;
        if ((*static_cast<Slot471a00Fn***>(object))[0x2c / 4](object) ==
            wanted) {
            return object;
        }
        ++cursor;
    } while (cursor !=
             Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) + Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)));
    return nullptr;
}

NFS_TAKE_EBX_CDECL_R(0, void*, FindByAnswer_471a00, (),
                     FindByAnswerBody_471a00)

}  // namespace nfs::ai

NFS_BIND_CODE(0x00471a00, nfs::ai::FindByAnswer_471a00);
NFS_DIAGNOSTIC_CODE(0x00471a00, nfs::ai::FindByAnswer_471a00);
