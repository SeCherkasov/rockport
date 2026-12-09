#include "core/hook.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The ring is emptied. Every node is unlinked and then let go through the first
// virtual of the object it belongs to, which lies a fixed distance in front of
// it. The loop reads the head again each time round rather than walking the
// links, because the object it just let go may have taken more of them with it.
template <unsigned Back>
void NFS_THISCALL DrainRing(void* self) {
    unsigned char** head = static_cast<unsigned char**>(self);
    while (*head != reinterpret_cast<unsigned char*>(self)) {
        unsigned char* node = *head;
        unsigned char* next = *reinterpret_cast<unsigned char**>(node);
        unsigned char* previous = *reinterpret_cast<unsigned char**>(node + 4);
        *reinterpret_cast<unsigned char**>(previous) = next;
        *reinterpret_cast<unsigned char**>(next + 4) = previous;
        void* owner =
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) - Back);
        if (owner == nullptr) {
            continue;
        }
        void** vtable = *reinterpret_cast<void***>(owner);
        reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(vtable[0])(
            owner, 1u);
    }
}

// Three numbers are written where the caller asked for them: by the object the
// field holds, if there is one, and from the shared zero vector otherwise.
template <unsigned Field, unsigned Slot>
void* NFS_THISCALL VectorOrDefault(void* self, void* out) {
    void* field = At<void*>(self, Field);
    if (field != nullptr) {
        void** vtable = *reinterpret_cast<void***>(field);
        return reinterpret_cast<void* (NFS_THISCALL *)(void*, void*)>(
            vtable[Slot / 4])(field, out);
    }
    At<unsigned>(out, 0) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<0>());
    At<unsigned>(out, 4) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<1>());
    At<unsigned>(out, 8) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<2>());
    return out;
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x006e9ef0,
    nfs::shape10::VectorOrDefault<0x28u, 0x6cu>);
NFS_DIAGNOSTIC_CODE(0x006e9ef0,
    nfs::shape10::VectorOrDefault<0x28u, 0x6cu>);
NFS_BIND_CODE(0x006ef6e0, nfs::shape10::DrainRing<0x18u>);
NFS_DIAGNOSTIC_CODE(0x006ef6e0, nfs::shape10::DrainRing<0x18u>);

}  // namespace
