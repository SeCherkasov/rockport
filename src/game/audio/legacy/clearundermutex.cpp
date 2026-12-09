#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/audio/legacy/cstatemgr_base.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



namespace nfs::audio {

int RegisterUnderMutex(void* fn);

}  // namespace nfs::audio

namespace nfs::shape14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A singly linked list hanging off field 0x10 and chained through field 4,
// walked with one call per node. The original peels the first turn out of the
// loop; the peeling is the compiler's and not the program's, so it is not
// repeated here. Only the called function differs between the copies.
template <unsigned Target>
void NFS_THISCALL CallEachInList(void* self) {
    auto* const cstatemgr_base = static_cast<::nfs::audio::CSTATEMGR_Base*>(self);
    for (void* node = cstatemgr_base->field_10; node != nullptr;
         node = At<void*>(node, 4)) {
        CodeAt<void NFS_THISCALL(void*)>(Target)(node);
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RegisterUnderMutexFn = decltype(::nfs::audio::RegisterUnderMutex);

// A field emptied. What was in it is passed to two of the runtime's own
// functions -- the first takes what the field pointed at, in ecx, and runs only
// if that is not null; the second takes the field's own value. Both go under
// the same lock. What the pair means is not written here because it has not
// been read: the shape is what the bytes are, and the field is cleared whether
// or not there was anything in it.
template <unsigned Field>
void NFS_THISCALL ClearUnderMutex(void* self) {
    void* const block = At<void*>(self, Field);
    if (block != nullptr) {
        void* const inner = *reinterpret_cast<void**>(block);
        if (inner != nullptr) {
            ::nfs::CodeAt<void* NFS_THISCALL(void*)>(0x00831782u)(inner);
        }
        ::nfs::Named<RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(block);
    }
    At<void*>(self, Field) = nullptr;
}

// The same, in the copy where the branch lands past the clearing rather than
// on it: there the field is left alone when it was empty to begin with. The
// write it skips would have put a zero where a zero already was, so this is not
// a difference in behaviour -- it is a difference in the bytes, and the shape
// is written from the bytes.
template <unsigned Field>
void NFS_THISCALL ClearUnderMutexIfSet(void* self) {
    void* const block = At<void*>(self, Field);
    if (block == nullptr) {
        return;
    }
    void* const inner = *reinterpret_cast<void**>(block);
    if (inner != nullptr) {
        ::nfs::CodeAt<void* NFS_THISCALL(void*)>(0x00831782u)(inner);
    }
    ::nfs::Named<RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(block);
    At<void*>(self, Field) = nullptr;
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x004d9570, nfs::shape14::CallEachInList<0x4d9010u>);
NFS_DIAGNOSTIC_CODE(0x004d9570, nfs::shape14::CallEachInList<0x4d9010u>);
NFS_BIND_CODE(0x004dc0f0, nfs::shape14::ClearUnderMutex<0x28u>);
NFS_DIAGNOSTIC_CODE(0x004dc0f0, nfs::shape14::ClearUnderMutex<0x28u>);
NFS_BIND_CODE(0x004e0c00, nfs::shape14::ClearUnderMutex<0x28u>);
NFS_DIAGNOSTIC_CODE(0x004e0c00, nfs::shape14::ClearUnderMutex<0x28u>);

}  // namespace
