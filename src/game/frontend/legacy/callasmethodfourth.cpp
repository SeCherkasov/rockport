#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// As above, but the object is the fourth argument rather than the first, and
// the first is not passed on at all.
template <unsigned Target>
unsigned CallAsMethodFourth(void*, void* b, void* c, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, void*)>(Target)(
        self, b, c);
}

// The argument goes on with a constant beside it, and the object goes on with
// them: the original never touches ecx, and its target reads it as `this`.
// Written as stdcall this shape dropped the object on the floor, and `make
// livein` said so for all seven copies at once -- which is what it is for.
template <unsigned Target, unsigned Second>
unsigned NFS_THISCALL ForwardWithConst(void* self, void* a) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, unsigned)>(Target)(
        self, a, Second);
}

// The object in the global is released through its first virtual and the
// global is cleared. Two spellings of it are in the image: in five copies
// the test jumps onto the clearing store, in two it jumps over it to the
// return. Both leave the global zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <auto Slot>
void ReleaseGlobalSlot() {
    void* held = *reinterpret_cast<void**>(Slot.Address());
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    *reinterpret_cast<unsigned*>(Slot.Address()) = 0u;
}

// One field is carried over from the first object to the second, and a cue is
// asked for with the second object's own handle. The object that plays it lives
// behind a global; the two trailing constants are the same in every copy.
template <unsigned Field, unsigned Cue>
void PlayCueForPair(void* from, void* to) {
    At<unsigned>(to, Field) = At<unsigned>(from, 0xc);
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(*reinterpret_cast<void**>(NFS_AT_INT(publishedFrontendController))),
        Cue, static_cast<const char*>(At<void*>(to, 0x10)), -1, 0xff);
}

// Two floats are asked for through pointers to the caller's own stack and only
// the first of them is the answer. The original leaves it on the x87 stack,
// which is where a float return goes.
template <unsigned Target>
float ComputePair(void* arg) {
    float out[2];
    // `CodeAt`, not `OriginalAt`: the original makes a plain `call Target`
    // here, and some of the targets are addresses we have since replaced.
    CodeAt<void(void*, float*, float*)>(Target)(arg, &out[1], &out[0]);
    return out[0];
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x00512660, nfs::shape4::ReleaseGlobalSlot<NFS_COPY_LOCATION(bss_0091CA68)>);
NFS_DIAGNOSTIC_CODE(0x00512660, nfs::shape4::ReleaseGlobalSlot<NFS_COPY_LOCATION(bss_0091CA68)>);
NFS_BIND_CODE(0x0051a110, nfs::shape4::ComputePair<0x514fd0u>);
NFS_DIAGNOSTIC_CODE(0x0051a110, nfs::shape4::ComputePair<0x514fd0u>);
NFS_BIND_CODE(0x0051a130, nfs::shape4::ComputePair<0x515520u>);
NFS_DIAGNOSTIC_CODE(0x0051a130, nfs::shape4::ComputePair<0x515520u>);
NFS_BIND_CODE(0x00521ce0, nfs::shape4::PlayCueForPair<0x44u, 0x4ebed0a1u>);
NFS_DIAGNOSTIC_CODE(0x00521ce0, nfs::shape4::PlayCueForPair<0x44u, 0x4ebed0a1u>);
NFS_BIND_CODE(0x00523c40, nfs::shape4::PlayCueForPair<0x2ecu, 0x6b7baa6fu>);
NFS_DIAGNOSTIC_CODE(0x00523c40, nfs::shape4::PlayCueForPair<0x2ecu, 0x6b7baa6fu>);
NFS_BIND_CODE(0x005246f0, nfs::shape4::PlayCueForPair<0x34cu, 0x6b7baa6fu>);
NFS_DIAGNOSTIC_CODE(0x005246f0, nfs::shape4::PlayCueForPair<0x34cu, 0x6b7baa6fu>);
NFS_BIND_CODE(0x00527c40, nfs::shape4::PlayCueForPair<0xf0u, 0x4b52b8a1u>);
NFS_DIAGNOSTIC_CODE(0x00527c40, nfs::shape4::PlayCueForPair<0xf0u, 0x4b52b8a1u>);
NFS_BIND_CODE(0x00527e80, nfs::shape4::ComputePair<0x524ee0u>);
NFS_DIAGNOSTIC_CODE(0x00527e80, nfs::shape4::ComputePair<0x524ee0u>);
NFS_BIND_CODE(0x00544c60, nfs::shape4::CallAsMethodFourth<0x53e2f0u>);
NFS_DIAGNOSTIC_CODE(0x00544c60, nfs::shape4::CallAsMethodFourth<0x53e2f0u>);
NFS_BIND_CODE(0x00544d40, nfs::shape4::CallAsMethodFourth<0x540cc0u>);
NFS_DIAGNOSTIC_CODE(0x00544d40, nfs::shape4::CallAsMethodFourth<0x540cc0u>);
NFS_BIND_CODE(0x006530a0, nfs::shape4::ForwardWithConst<0x653050u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x006530a0, nfs::shape4::ForwardWithConst<0x653050u, 0x0u>);

}  // namespace
