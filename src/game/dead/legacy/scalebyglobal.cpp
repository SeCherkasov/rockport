#include "game/math/scalar/turn_units.h"
#include "core/fill.h"
#include "core/original_data/location.h"
#include "core/original_data/dead/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "game/sim/object_lists.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object is wiped clean, word by word, and its size is the only thing that
// changes between the copies. The original writes it as `rep stos`, and so
// must we: a plain loop does not survive -O3, GCC hands it to memset, and
// that is a call the original never makes. See core/fill.h.
template <unsigned Words>
void NFS_THISCALL ClearWords(void* self) {
    ::nfs::ZeroWordsBlock(self, Words);
}

// The argument is scaled by a constant that lives in the image rather than in
// the instruction, and comes back the way a float comes back: in st(0).
template <auto Factor>
float ScaleByGlobal(float value) {
    return value * *reinterpret_cast<const float*>(Factor.Address());
}

// The argument is let go through its first virtual and then struck off a list
// the fixed object keeps.
template <auto Object, unsigned Target>
unsigned ReleaseThenUnregister(void* a) {
    void** vtable = *reinterpret_cast<void***>(a);
    reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(vtable[0])(a, 0u);
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(
        reinterpret_cast<void*>(Object.Address()), a);
}

// Three arguments go on unchanged, and the two sides clean up differently: the
// original takes its own three off the stack and leaves the target's to the
// target.
template <unsigned Target>
unsigned NFS_STDCALL ForwardThreeCdecl(void* a, void* b, void* c) {
    return CodeAt<unsigned(void*, void*, void*)>(Target)(a, b, c);
}

// The question is passed to whatever the field holds, through that object's own
// table, and an empty field answers nothing.
template <unsigned Field, unsigned Slot>
unsigned NFS_THISCALL AskFieldVirtual(void* self) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return 0u;
    }
    void** vtable = *reinterpret_cast<void***>(field);
    return reinterpret_cast<unsigned (NFS_THISCALL *)(void*)>(
        vtable[Slot / 4])(field);
}

// The object is brought up to date and then one of its fields is the answer.
template <unsigned Target, unsigned Field>
unsigned NFS_THISCALL CallThenReadField(void* self) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
    return At<unsigned>(self, Field);
}

// The ring is walked all the way round and nothing is done with what is found.
// That is not a misreading: the original loads each link and drops it, which
// only makes sense as a check that the ring is whole -- a torn one faults here
// rather than later. The load is written through a volatile pointer so that it
// survives, and the sentinel comes back the way the original leaves it in eax.
template <unsigned Field>
void* NFS_THISCALL WalkRing(void* self) {
    void* stop =
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + Field);
    void* node = At<void*>(self, Field);
    while (node != stop) {
        node = *reinterpret_cast<void* volatile*>(node);
    }
    return node;
}

// The object is linked in ahead of the list head, which in a ring means at the
// end. The old last link is read before anything is written, which is what lets
// the original get away with being handed its own list.
inline void NFS_THISCALL LinkBefore(void* self, void* list) {
    unsigned char* node = static_cast<unsigned char*>(self);
    unsigned char* head = static_cast<unsigned char*>(list);
    unsigned char* last = *reinterpret_cast<unsigned char**>(head + 4);
    *reinterpret_cast<unsigned char**>(last) = node;
    *reinterpret_cast<unsigned char**>(head + 4) = node;
    *reinterpret_cast<unsigned char**>(node + 4) = last;
    *reinterpret_cast<unsigned char**>(node) = head;
}

// What the field holds is let go through its own table, and the field is
// emptied afterwards.
template <unsigned Field, unsigned Slot>
void NFS_THISCALL ReleaseFieldVirtual(void* self) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return;
    }
    void** vtable = *reinterpret_cast<void***>(field);
    reinterpret_cast<void (NFS_THISCALL *)(void*)>(vtable[Slot / 4])(field);
    At<unsigned>(self, Field) = 0u;
}

// Three words of nothing and a fourth out of the image. The original keeps the
// object in eax from its first instruction, so it comes back as the answer.
template <unsigned Fourth>
void* NFS_THISCALL ConstructThreeZeroAndConst(void* self) {
    At<unsigned>(self, 0) = 0u;
    At<unsigned>(self, 4) = 0u;
    At<unsigned>(self, 8) = 0u;
    At<unsigned>(self, 0xc) = []() -> unsigned {
        if constexpr (Fourth == 0x00890978u) {
            return NFS_AT(sharedZeroSentinel);
        } else {
            static_assert(Fourth == 0x3f800000u);
            return Fourth;
        }
    }();
    return self;
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x004024c0, nfs::shape8::ConstructThreeZeroAndConst<0x890978u>);
NFS_DIAGNOSTIC_CODE(0x004024c0, nfs::shape8::ConstructThreeZeroAndConst<0x890978u>);
NFS_BIND_CODE(0x006be770, nfs::shape8::ForwardThreeCdecl<0x6d1260u>);
NFS_DIAGNOSTIC_CODE(0x006be770, nfs::shape8::ForwardThreeCdecl<0x6d1260u>);
NFS_BIND_CODE(0x0078cae0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x960u>);
NFS_DIAGNOSTIC_CODE(0x0078cae0, nfs::shape8::CallThenReadField<0x78c9e0u, 0x960u>);

}  // namespace
