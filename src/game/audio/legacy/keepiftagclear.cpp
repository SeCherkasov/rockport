#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void* self, unsigned wanted, unsigned unused);
}  // namespace nfs::audio



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object in the field is released through its first virtual and the
// field is cleared. Two spellings of it are in the image: in half the
// copies the test jumps over the clearing store, in the other half it jumps
// onto it. Both leave the field zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <unsigned Field>
void NFS_THISCALL ReleaseSlot(void* self) {
    void* held = At<void*>(self, Field);
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    At<void*>(self, Field) = nullptr;
}

// One item is fetched Count times and released through its second virtual, and
// the object is marked done afterwards.
template <unsigned Count, unsigned First, unsigned Second>
void NFS_THISCALL RepeatVirtualSix(void* self, unsigned) {
    for (unsigned i = 0; i < Count; ++i) {
        void* item = ::nfs::Named<void* NFS_THISCALL(void*, unsigned, unsigned)>(&::nfs::audio::CSTATEMGR_Base_CreateState)(self, 0u, First);
        void** vtable = *reinterpret_cast<void***>(item);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[1])(
            item, Second);
    }
    At<unsigned char>(self, 0x18) = 1u;
}

// The item's second virtual answers with a record, and the item is kept only
// while that record carries no tag.
template <unsigned Field>
void NFS_THISCALL KeepIfTagClear(void* self, void* item) {
    void** vtable = *reinterpret_cast<void***>(item);
    void* record = reinterpret_cast<void* NFS_THISCALL (*)(void*)>(vtable[1])(
        item);
    if ((At<unsigned>(record, 0) & 0xfff0u) == 0u) {
        At<void*>(self, Field) = item;
    }
}

// As above, but the item is kept while the tag is this one
template <unsigned Tag, unsigned Field>
void NFS_THISCALL KeepIfTagEquals(void* self, void* item) {
    void** vtable = *reinterpret_cast<void***>(item);
    void* record = reinterpret_cast<void* NFS_THISCALL (*)(void*)>(vtable[1])(
        item);
    if ((At<unsigned>(record, 0) & 0xfff0u) == Tag) {
        At<void*>(self, Field) = item;
    }
}

// The seventh virtual of the object, with the second and third arguments and a
// zero. The first argument is not looked at, and neither does the original.
//
// `make abi` cannot check this one and says so: GCC makes it a sibling call,
// so there is no `ret` of ours to compare. Read by hand instead. Our code
// writes the three words the target wants over its own incoming slots -- the
// second argument, the third, and a zero -- and jumps. The target is thiscall
// and takes those twelve bytes off itself on the way back to our caller, who
// pushed exactly twelve. That is what the original's `ret 0xc` does after its
// own call, so the stack balances the same way by a different road.
inline unsigned NFS_THISCALL VirtualForwardThree(void* self, void*, void* b,
                                                 void* c) {
    void** vtable = *reinterpret_cast<void***>(self);
    return reinterpret_cast<unsigned NFS_THISCALL (*)(void*, void*, void*,
                                                      unsigned)>(vtable[6])(
        self, b, c, 0u);
}
// The object behind a global answers through one of its virtuals, and the only
// argument is handed on unchanged.
template <auto Global, unsigned Slot>
unsigned CallGlobalVirtual(void* arg) {
    void* self = *reinterpret_cast<void**>(Global.Address());
    void** vtable = *reinterpret_cast<void***>(self);
    return reinterpret_cast<unsigned (NFS_THISCALL *)(void*, void*)>(
        vtable[Slot / 4])(self, arg);
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x00445300, nfs::shape4::CallGlobalVirtual<NFS_COPY_LOCATION(bss_009117F4), 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00445300, nfs::shape4::CallGlobalVirtual<NFS_COPY_LOCATION(bss_009117F4), 0x2cu>);
NFS_BIND_CODE(0x0049a520, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0049a520, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x0049aee0, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0049aee0, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x0049be10, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0049be10, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x004b3760, nfs::shape4::KeepIfTagEquals<0x40u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x004b3760, nfs::shape4::KeepIfTagEquals<0x40u, 0x28u>);
NFS_BIND_CODE(0x004dd690, nfs::shape4::ReleaseSlot<0x44u>);
NFS_DIAGNOSTIC_CODE(0x004dd690, nfs::shape4::ReleaseSlot<0x44u>);
NFS_BIND_CODE(0x004dd9d0, nfs::shape4::KeepIfTagClear<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x004dd9d0, nfs::shape4::KeepIfTagClear<0x4cu>);
NFS_BIND_CODE(0x004dd9f0, nfs::shape4::ReleaseSlot<0x44u>);
NFS_DIAGNOSTIC_CODE(0x004dd9f0, nfs::shape4::ReleaseSlot<0x44u>);
NFS_BIND_CODE(0x004dde80, nfs::shape4::KeepIfTagClear<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x004dde80, nfs::shape4::KeepIfTagClear<0x2cu>);
NFS_BIND_CODE(0x004dea30, nfs::shape4::KeepIfTagEquals<0x60u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x004dea30, nfs::shape4::KeepIfTagEquals<0x60u, 0x28u>);
NFS_BIND_CODE(0x004df060, nfs::shape4::KeepIfTagClear<0x110u>);
NFS_DIAGNOSTIC_CODE(0x004df060, nfs::shape4::KeepIfTagClear<0x110u>);
NFS_BIND_CODE(0x004e0c40, nfs::shape4::KeepIfTagClear<0x40u>);
NFS_DIAGNOSTIC_CODE(0x004e0c40, nfs::shape4::KeepIfTagClear<0x40u>);
NFS_BIND_CODE(0x004e0ef0, nfs::shape4::KeepIfTagEquals<0xf0u, 0x30u>);
NFS_DIAGNOSTIC_CODE(0x004e0ef0, nfs::shape4::KeepIfTagEquals<0xf0u, 0x30u>);
NFS_BIND_CODE(0x004e5c00, nfs::shape4::RepeatVirtualSix<0x6u, 0xfu, 0xfu>);
NFS_DIAGNOSTIC_CODE(0x004e5c00, nfs::shape4::RepeatVirtualSix<0x6u, 0xfu, 0xfu>);
NFS_BIND_CODE(0x004e61a0, nfs::shape4::RepeatVirtualSix<0x5u, 0x1u, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x004e61a0, nfs::shape4::RepeatVirtualSix<0x5u, 0x1u, 0x1u>);

}  // namespace
