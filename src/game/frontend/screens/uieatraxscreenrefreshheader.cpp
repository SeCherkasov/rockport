#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/frontend/legacy/class_0089c8e0.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::sweep26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// -------------------------------------------------------------------------
// 0x00515C00 as the original writes it, and as the six bodies below inline
// it. Left out of the replacement list on purpose: see the head of the file.
//
// The sink is a single object with a vtable, and the notification is its
// first slot. Bit 0x400000 goes in twice -- once with the new value, once
// with bit 1 taken back out after the sink has looked -- and the second store
// is not redundant: the sink may have set bit 1 itself while it ran.
using SinkNotifyFn = void NFS_THISCALL(void*, void*);

void NotifyHashChange(void* widget, unsigned hash) {
    if (widget == nullptr) {
        return;
    }
    At<unsigned>(widget, 0x1c) |= 0x400000u;
    At<unsigned>(widget, 0x60) = hash;

    void* const sink = NFS_OBJ(bss_0091DD08);
    if (sink != nullptr) {
        SinkNotifyFn** const vtable = *reinterpret_cast<SinkNotifyFn***>(sink);
        vtable[0](sink, widget);
    }
    At<unsigned>(widget, 0x1c) =
        (At<unsigned>(widget, 0x1c) & ~2u) | 0x400000u;
}

// -------------------------------------------------------------------------
// The debug-tweak sinks. Both are cdecl and variadic in the original; every
// call site in this file passes exactly the arguments spelled out here.
//
// 0x005252D0 takes the context, the identifier of the field, a printf-style
// name and one value. 0x00525220 takes the context, the identifier and a
// hash -- no name, because the name is the hash.
using TweakTextFn = int (void*, unsigned, const char*, ...);

void TweakLiteral(void* context, unsigned field, unsigned literal,
                  unsigned value) {
    ::nfs::frontend::FormatPackageText(
        context, field, reinterpret_cast<const char*>(literal), value);
}

// The interface object the tweak bodies all start from: the tenth word of
// whatever 0x0091CF90 points at.
void* Interface() {
    return At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
}

// `neg; sbb; and; add` -- the flag picks one of two hashes. Written out here
// because the six bodies that use it differ only in the two constants and in
// which byte they read.
unsigned PickHash(unsigned char flag, unsigned when_clear, unsigned added) {
    return flag != 0 ? (when_clear + added) : when_clear;
}

}  // namespace

// 0051DEF0: compatibility entry for the canonical EA Trax owner.
void NFS_THISCALL UIEATraxScreen_RefreshHeader(void* self) {
    static_cast<::nfs::frontend::UIEATraxScreen*>(self)->RefreshHeader();
}

// 0x00521710. The same again, one byte the other way, and without the
// virtual call that opens the other two.
void NFS_THISCALL PublishFlagged_521710(void* self) {
    auto* const screen = static_cast<::nfs::frontend::Class_0089C8E0*>(self);
    const unsigned char flag = At<unsigned char>(NFS_OBJ(bss_0091CA68), 0x14c);
    NotifyHashChange(screen->field_30,
                     PickHash(flag, 0x00193f3eu, 0x5b41928bu));
    NotifyHashChange(screen->field_2c, 0xcb6b7cffu);
}

// ===========================================================================
// The debug-tweak registrations.
// ===========================================================================

// 0x0052C760. One field, and only while the object is in state 2.
void NFS_THISCALL Register_52c760(void* self) {
    if (At<unsigned>(self, 0x2c) != 2u) {
        return;
    }
    void* const ui = Interface();
    void* const context = At<void*>(self, 0x10);
    const char* const value = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(ui));
    TweakLiteral(context, 0x03cc94d6u, NFS_AT(rdata_0089D398),
                 reinterpret_cast<unsigned>(value));
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x0051def0, nfs::sweep26::UIEATraxScreen_RefreshHeader);
NFS_DIAGNOSTIC_CODE(0x0051def0, nfs::sweep26::UIEATraxScreen_RefreshHeader);
NFS_BIND_CODE(0x00521710, nfs::sweep26::PublishFlagged_521710);
NFS_DIAGNOSTIC_CODE(0x00521710, nfs::sweep26::PublishFlagged_521710);

NFS_BIND_CODE(0x0052c760, nfs::sweep26::Register_52c760);
NFS_DIAGNOSTIC_CODE(0x0052c760, nfs::sweep26::Register_52c760);
