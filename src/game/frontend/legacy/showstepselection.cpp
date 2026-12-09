#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "core/original_data/location.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/fengtransferflagstochildren.h"
#include "game/frontend/legacy/class_0089caa0.h"
#include "game/frontend/legacy/class_0089c2dc.h"
#include "game/frontend/legacy/class_0089c55c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void* self, unsigned slot);
}  // namespace nfs::attrib


namespace nfs::str {

unsigned HashFormatted(const char* format, ...);

}  // namespace nfs::str

namespace nfs::frontend {

// game/frontend/legacy/hashtable.cpp, game/frontend/legacy/nodewalk.cpp; by name, same
// reason.
unsigned FindOrFallback(unsigned key);
void MarkSubtree(void* node);
void ClearSubtree(void* node);

}  // namespace nfs::frontend

namespace nfs::sweep31 {

// game/frontend/legacy/clipagainstaxis.cpp; by name, same reason. The third argument
// is a flag byte in the original -- `cmp` on the low byte of the stack slot --
// so the pointer the callers here carry goes through a narrowing cast.
void NFS_THISCALL SelectNodeState_5739d0(void* self, void* record,
                                         char alsoSecond);

}  // namespace nfs::sweep31


namespace nfs::sweep22 {

// game/frontend/legacy/checkrecordlevel.cpp; by name, same reason.
int NFS_THISCALL Request_599970(void* self);

}  // namespace nfs::sweep22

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

unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The four bodies at 0x0052DD80, 0x0052ED00 and 0x0052D8F0 take `this` in the
// middle of their object -- they are the second base of a class with two --
// and read the object they belong to out of the word four-and-twenty bytes
// below. Not an offset into the object: the word stored there.
void* Owner(void* self) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(self) - 0x1c);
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

// 0x00515D70: the same shape one level down -- a readout, a format and one
// value. Variadic in the original as well.
using PostFn = int (void*, const char*, ...);


void TweakNamed(void* context, unsigned field, unsigned name, unsigned value) {
    const char* const text =
        reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(
            name));
    ::nfs::frontend::FormatPackageText(context, field, text, value);
}

void TweakHash(void* context, unsigned field, unsigned hash) {
    ::nfs::frontend::language::SetObjectTextKey(context, field, hash);
}

void PostNamed(void* readout, unsigned name, unsigned value) {
    const char* const text =
        reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(
            name));
    ::nfs::frontend::FEString::Format(readout, text, value);
}

void PostLiteral(void* readout, unsigned literal, unsigned value) {
    ::nfs::frontend::FEString::Format(
        readout, reinterpret_cast<const char*>(literal), value);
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

// ===========================================================================
// The notification shape.
// ===========================================================================

// 0x00515C50. Publish the second word of the handler as the widget's value,
// but only for a widget in state 2. `ret 4` and an answer of one in al.
unsigned char NFS_THISCALL PublishIfState_515c50(void* self, void* widget) {
    if (At<unsigned>(widget, 0x18) == 2u) {
        NotifyHashChange(widget, At<unsigned>(self, 0x04));
    }
    return 1u;
}

// 0x00520630. A virtual call first -- slot 4, no arguments -- then two
// notifications: a hash chosen by a byte of 0x0091CA68 into the widget at
// +0x30, and a fixed one into the widget at +0x2C.
using RefreshFn = void NFS_THISCALL(void*);

void NFS_THISCALL PublishFlagged_520630(void* self) {
    RefreshFn** const vtable = *reinterpret_cast<RefreshFn***>(self);
    vtable[4](self);

    const unsigned char flag = At<unsigned char>(NFS_OBJ(bss_0091CA68), 0x14d);
    NotifyHashChange(At<void*>(self, 0x30),
                     PickHash(flag, 0x417b25e4u, 0x2f64ea54u));
    NotifyHashChange(At<void*>(self, 0x2c), 0xda3cddbbu);
}

// 0x00520750. The same, one byte along and with a different second hash.
void NFS_THISCALL PublishFlagged_520750(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089C55C*>(self);
    RefreshFn** const vtable = *reinterpret_cast<RefreshFn***>(self);
    vtable[4](self);

    const unsigned char flag = At<unsigned char>(NFS_OBJ(bss_0091CA68), 0x14e);
    NotifyHashChange(obj->field_30,
                     PickHash(flag, 0x417b25e4u, 0x2f64ea54u));
    NotifyHashChange(obj->field_2c, 0x9b985275u);
}

// 0x00523D10. The hash comes out of a jump table on 0x0091CBE4: the byte
// table at 0x00523DC0 maps 0..11 onto five arms, and eight of the twelve --
// three through ten -- land on the arm that publishes nothing. Anything
// above eleven takes the same road.
void NFS_THISCALL PublishStage_523d10(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089CAA0*>(self);
    const unsigned stage = NFS_OBJ(bss_0091CBE0, .field_04_bits);

    unsigned hash;
    switch (stage) {
        case 0u:  hash = 0xb94fd70eu; break;
        case 1u:  hash = 0x034fa2c1u; break;
        case 2u:  hash = 0x6f547e4cu; break;
        case 11u: hash = 0x7105fb23u; break;
        default:  hash = 0u;          break;
    }
    NotifyHashChange(At<void*>(self, 0x30), hash);
    NotifyHashChange(obj->field_2c, 0xfd81b9f7u);
}

// ===========================================================================
// The axis handlers at 0x00523DF0, 0x00523EF0 and 0x00523FF0. One body, three
// globals. Two commands step the selection, everything else leaves it where
// it is -- and either way the two virtual calls happen.
//
// The wrap is not symmetric in form: down goes through `dec` and a test of
// the sign, up through `inc` and a comparison against two. Both end at the
// same three values, 0..2, but the down arm would let a selection that was
// already out of range above stay there.
// ===========================================================================
template <auto Selection>
void NFS_THISCALL StepSelection(void* self, unsigned, unsigned command) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089CAA0*>(self);
    int value = Global<int>(Selection.Address());
    if (command == 0x9120409eu) {
        if (--value < 0) {
            value = 2;
        }
    } else if (command == 0xb5971bf1u) {
        if (++value > 2) {
            value = 0;
        }
    }
    Global<int>(Selection.Address()) = value;

    obj->field_2a = 1u;

    void** const vtable = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL*)(void*, unsigned)>(vtable[0x0e])(
        self, command);

    void** const again = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL*)(void*)>(again[0x03])(self);
}

// 0x0052ED00. 0x0052E5F0's fields on a second base, and reading 0x0091CA35
// rather than 0x0091CA34. The tail is a jump into 0x00593910, so the answer
// is that call's answer.
void* NFS_THISCALL Register_52ed00(void* self) {
    void* const ui = Interface();

    TweakNamed(Owner(self), 0x1232703au, 0xe21d083cu,
               reinterpret_cast<unsigned>(Field(ui, 0x314)));

    TweakHash(Owner(self), 0x001e4fdau,
              PickHash(NFS_OBJ(bss_0091CA35, .field_00), 0x56e940f4u,
                       0x3ff4b410u));
    TweakHash(Owner(self), 0x0dd2f4fbu,
              PickHash(NFS_OBJ(bss_0091CA35, .field_00), 0xa88b3fc5u,
                       0xacc07df0u));
    TweakHash(Owner(self), 0x9ae9b5cdu,
              PickHash(NFS_OBJ(bss_0091CA35, .field_00), 0xa88b3fc5u,
                       0xacc07df0u));

    return reinterpret_cast<void*>(static_cast<frontend::ArrayScroller*>(self)->RefreshWithReply());
}

// 0x0052DD80. The first four of 0x0052CA00's fields on a second base, with
// the fourth carrying a different identifier. Same tail.
void* NFS_THISCALL Register_52dd80(void* self) {
    using QueryFn = unsigned NFS_THISCALL(void*);
    using QueryIndexFn = unsigned NFS_THISCALL(void*, unsigned);

    void* const ui = Interface();
    unsigned char* const source = Field(ui, 0x414);

    TweakNamed(Owner(self), 0x1232703au, 0xe21d083cu,
               reinterpret_cast<unsigned>(Field(ui, 0x314)));

    TweakNamed(Owner(self), 0xe3da78e7u, 0x6031106eu,
               reinterpret_cast<unsigned>(attrib::UserProfile::Name(
                   reinterpret_cast<const attrib::UserProfile*>(ui))));

    TweakNamed(Owner(self), 0xe3da78e8u, 0x364e4525u,
               static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(source))));

    TweakNamed(Owner(self), 0x358672ccu, 0xa355feddu,
               ::nfs::Named<QueryIndexFn>(&::nfs::attrib::CareerPursuitScores_GetValue)(Field(ui, 0x9c24), 7u));

    return reinterpret_cast<void*>(static_cast<frontend::ArrayScroller*>(self)->RefreshWithReply());
}


// 0x0052D8F0. Five fields on a second base, the last two of them optional:
// a query that answers zero is named by a fixed hash instead, and the query
// is made twice -- once to test and once for the answer -- exactly as the
// original does it.
void* NFS_THISCALL Register_52d8f0(void* self) {
    using QueryFn = unsigned NFS_THISCALL(void*);

    void* const ui = Interface();
    unsigned char* const source = Field(ui, 0x414);
    unsigned char* const second = Field(ui, 0x90e0);

    TweakNamed(Owner(self), 0x1232703au, 0xe21d083cu,
               reinterpret_cast<unsigned>(Field(ui, 0x314)));

    TweakNamed(Owner(self), 0x1fffb988u, 0x6031106eu,
               reinterpret_cast<unsigned>(attrib::UserProfile::Name(
                   reinterpret_cast<const attrib::UserProfile*>(ui))));

    TweakNamed(Owner(self), 0x1fffb989u, 0x364e4525u,
               static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(source))));

    const unsigned first_name =
        ::nfs::CodeAt<QueryFn>(0x00599c50u)(source) != 0u
            ? ::nfs::CodeAt<QueryFn>(0x00599c50u)(source)
            : 0x73af0386u;
    TweakNamed(Owner(self), 0x1fffb98au, 0xfbaf89dfu,
               ::nfs::frontend::FindOrFallback(first_name));

    const unsigned second_name =
        static_cast<unsigned>(::nfs::sweep22::Request_599970(second)) != 0u
            ? static_cast<unsigned>(::nfs::sweep22::Request_599970(second))
            : 0x73af0386u;
    TweakNamed(Owner(self), 0x1fffb98bu, 0x074a86e1u,
               ::nfs::frontend::FindOrFallback(second_name));

    return reinterpret_cast<void*>(static_cast<frontend::ArrayScroller*>(self)->RefreshWithReply());
}

// ===========================================================================
// The widget notifications. All four forward to 0x005739D0 first and then do
// nothing at all if the record is absent -- the forward happens either way.
// ===========================================================================
// 0x005739D0 is frontend/clipagainstaxis.cpp's now, so the forward goes by
// name.

// 0x0051D3A0. One notification out of +0x11C and one name out of +0x18.
void NFS_THISCALL Show_51d3a0(void* self, void* record, void* second) {
    ::nfs::sweep31::SelectNodeState_5739d0(
        self, record, static_cast<char>(reinterpret_cast<unsigned>(second)));
    if (record == nullptr) {
        return;
    }
    NotifyHashChange(At<void*>(self, 0x14), At<unsigned>(record, 0x11c));
    PostLiteral(At<void*>(self, 0x18), NFS_AT(singleStringFormat),
                reinterpret_cast<unsigned>(Field(record, 0x18)));
}

// 0x0051E2F0. Three fields: the first notified, the other two printed.
void NFS_THISCALL Show_51e2f0(void* self, void* record, void* second) {
    ::nfs::sweep31::SelectNodeState_5739d0(
        self, record, static_cast<char>(reinterpret_cast<unsigned>(second)));
    if (record == nullptr) {
        return;
    }
    NotifyHashChange(At<void*>(self, 0x14), At<unsigned>(record, 0x18));
    PostLiteral(At<void*>(self, 0x18), NFS_AT(rdata_0089C2BC, 0x14), At<unsigned>(record, 0x1c));
    PostLiteral(At<void*>(self, 0x1c), NFS_AT(rdata_0089C2BC, 0x14), At<unsigned>(record, 0x20));
}

// 0x0051E660. The same three fields, with the notification in the middle
// rather than at the front.
void NFS_THISCALL Show_51e660(void* self, void* record, void* second) {
    ::nfs::sweep31::SelectNodeState_5739d0(
        self, record, static_cast<char>(reinterpret_cast<unsigned>(second)));
    if (record == nullptr) {
        return;
    }
    PostLiteral(At<void*>(self, 0x14), NFS_AT(rdata_0089C2BC, 0x14), At<unsigned>(record, 0x18));
    NotifyHashChange(At<void*>(self, 0x18), At<unsigned>(record, 0x1c));
    PostLiteral(At<void*>(self, 0x1c), NFS_AT(rdata_0089C2BC, 0x14), At<unsigned>(record, 0x20));
}

// 0x0051E480. Eight fields. Six carry a name of their own; the seventh is
// different in kind -- its value is itself a hash, looked up and then used as
// the text of a field whose format is the plain one.
void NFS_THISCALL Show_51e480(void* self, void* record, void* second) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089C2DC*>(self);
    ::nfs::sweep31::SelectNodeState_5739d0(
        self, record, static_cast<char>(reinterpret_cast<unsigned>(second)));
    if (record == nullptr) {
        return;
    }
    NotifyHashChange(obj->field_14, At<unsigned>(record, 0x18));
    PostNamed(obj->field_18, 0xdfc1111bu, At<unsigned>(record, 0x20));
    PostNamed(obj->field_1c, 0x092d727eu, At<unsigned>(record, 0x24));
    PostNamed(obj->field_20, 0x71dad325u, At<unsigned>(record, 0x28));
    PostLiteral(obj->field_24, NFS_AT(singleStringFormat),
                ::nfs::frontend::FindOrFallback(At<unsigned>(record,
                                                                   0x1c)));
    PostNamed(obj->field_28, 0x49f29e04u, At<unsigned>(record, 0x2c));
    PostNamed(obj->field_2c, 0x42eb2e82u, At<unsigned>(record, 0x30));
}

// 0x0051FD60. The same shape with a hash built on the spot out of the first
// byte of the string at +0x18, and a subtree walk chosen by the byte at
// +0x17. Which walk is which matters: a byte that is set clears the flags,
// a byte that is clear sets them.
void NFS_THISCALL Show_51fd60(void* self, void* record, void* second) {
    ::nfs::sweep31::SelectNodeState_5739d0(
        self, record, static_cast<char>(reinterpret_cast<unsigned>(second)));
    if (record == nullptr) {
        return;
    }
    const unsigned hash = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B0F4)),
        static_cast<unsigned>(*At<unsigned char*>(record, 0x18)));
    NotifyHashChange(At<void*>(self, 0x18), hash);

    if (At<unsigned char>(record, 0x17) != 0u) {
        ::nfs::frontend::ClearSubtree(At<void*>(self, 0x14));
    } else {
        ::nfs::frontend::MarkSubtree(At<void*>(self, 0x14));
    }
}

// 0x00516270. Fold this object's mask into every child of a node, and tell
// the object about each -- slot 1 of its own vtable, one child at a time.
//
// Only a node of kind five has children, and the count at +0x60 is signed:
// zero or less means none. The chain steps by +0x4 and is walked exactly the
// counted number of times, with no test for the end of it.
unsigned char NFS_THISCALL FEngTransferFlagsToChildren_Callback(void* self, void* node) {
    auto* const fengtransferflagstochildren = static_cast<::nfs::frontend::FEngTransferFlagsToChildren*>(self);
    using VisitFn = void NFS_THISCALL(void*, void*);

    if ((fengtransferflagstochildren->field_4 & At<unsigned>(node, 0x1c)) == 0u) {
        return 1u;
    }
    if (At<unsigned>(node, 0x18) != 5u) {
        return 1u;
    }

    void* child = At<void*>(node, 0x64);
    int remaining = At<int>(node, 0x60);
    if (remaining <= 0) {
        return 1u;
    }
    do {
        At<unsigned>(child, 0x1c) |= fengtransferflagstochildren->field_4;
        VisitFn** const vtable = *reinterpret_cast<VisitFn***>(self);
        vtable[1](self, child);
        child = At<void*>(child, 0x04);
    } while (--remaining != 0);
    return 1u;
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x00515c50, nfs::sweep26::PublishIfState_515c50);
NFS_DIAGNOSTIC_CODE(0x00515c50, nfs::sweep26::PublishIfState_515c50);
NFS_BIND_CODE(0x00520630, nfs::sweep26::PublishFlagged_520630);
NFS_DIAGNOSTIC_CODE(0x00520630, nfs::sweep26::PublishFlagged_520630);
NFS_BIND_CODE(0x00520750, nfs::sweep26::PublishFlagged_520750);
NFS_DIAGNOSTIC_CODE(0x00520750, nfs::sweep26::PublishFlagged_520750);
NFS_BIND_CODE(0x00523d10, nfs::sweep26::PublishStage_523d10);
NFS_DIAGNOSTIC_CODE(0x00523d10, nfs::sweep26::PublishStage_523d10);

NFS_BIND_CODE(0x00523df0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0x8)>);
NFS_DIAGNOSTIC_CODE(0x00523df0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0x8)>);
NFS_BIND_CODE(0x00523ef0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x00523ef0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0xc)>);
NFS_BIND_CODE(0x00523ff0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x00523ff0, nfs::sweep26::StepSelection<NFS_COPY_LOCATION(bss_0091CBE0, 0x10)>);
NFS_BIND_CODE(0x0052d8f0, nfs::sweep26::Register_52d8f0);
NFS_DIAGNOSTIC_CODE(0x0052d8f0, nfs::sweep26::Register_52d8f0);
NFS_BIND_CODE(0x0052dd80, nfs::sweep26::Register_52dd80);
NFS_DIAGNOSTIC_CODE(0x0052dd80, nfs::sweep26::Register_52dd80);
NFS_BIND_CODE(0x0052ed00, nfs::sweep26::Register_52ed00);
NFS_DIAGNOSTIC_CODE(0x0052ed00, nfs::sweep26::Register_52ed00);

NFS_BIND_CODE(0x0051d3a0, nfs::sweep26::Show_51d3a0);
NFS_DIAGNOSTIC_CODE(0x0051d3a0, nfs::sweep26::Show_51d3a0);
NFS_BIND_CODE(0x0051e2f0, nfs::sweep26::Show_51e2f0);
NFS_DIAGNOSTIC_CODE(0x0051e2f0, nfs::sweep26::Show_51e2f0);
NFS_BIND_CODE(0x0051e480, nfs::sweep26::Show_51e480);
NFS_DIAGNOSTIC_CODE(0x0051e480, nfs::sweep26::Show_51e480);
NFS_BIND_CODE(0x0051e660, nfs::sweep26::Show_51e660);
NFS_DIAGNOSTIC_CODE(0x0051e660, nfs::sweep26::Show_51e660);
NFS_BIND_CODE(0x0051fd60, nfs::sweep26::Show_51fd60);
NFS_DIAGNOSTIC_CODE(0x0051fd60, nfs::sweep26::Show_51fd60);
NFS_BIND_CODE(0x00516270, nfs::sweep26::FEngTransferFlagsToChildren_Callback);
NFS_DIAGNOSTIC_CODE(0x00516270, nfs::sweep26::FEngTransferFlagsToChildren_Callback);
