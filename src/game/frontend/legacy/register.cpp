#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c9a4.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void* self, unsigned slot);
}  // namespace nfs::attrib


namespace nfs::str {

// game/string/format.cpp; by name, or the call lands back on our own hook.
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
unsigned HashFormatted(const char* format, ...);

}  // namespace nfs::str

namespace nfs::frontend {

// game/frontend/legacy/hashtable.cpp, game/frontend/legacy/nodewalk.cpp; by name, same
// reason.
unsigned FindOrFallback(unsigned key);

}  // namespace nfs::frontend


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

void TweakLiteral(void* context, unsigned field, unsigned literal,
                  unsigned value) {
    ::nfs::frontend::FormatPackageText(
        context, field, reinterpret_cast<const char*>(literal), value);
}

void TweakHash(void* context, unsigned field, unsigned hash) {
    ::nfs::frontend::language::SetObjectTextKey(context, field, hash);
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

// 0x00521A60. A readout gets a name unconditionally; the widget at +0x30
// gets either a fixed hash or, when the string at +0x18C is not empty, that
// string. The address of the string is taken before the test and used as the
// format -- the caller's text is the format, which is what the original does.
void NFS_THISCALL PublishName_521a60(void* self) {
    auto* const widget = static_cast<::nfs::frontend::Class_0089C9A4*>(self);
    PostLiteral(widget->field_2c, NFS_AT(sharedZeroSentinel), 0u);

    unsigned char* const text = Field(self, 0x18c);
    if (*text == 0u) {
        NotifyHashChange(widget->field_30, 0xbb298a80u);
    } else {
        ::nfs::frontend::FEString::Format(
            widget->field_30, reinterpret_cast<const char*>(text));
    }
}


// 0x0052FA50. Six fields of the counter at 0x0091CA3C: one printed into a
// buffer through 0x00515E20 and handed over as text, five hashed with a
// format apiece. The buffer the original gives 0x00515E20 is twenty-eight
// bytes and the size it declares is thirty-two -- which is exactly why the
// function it calls ignores the size.
void NFS_THISCALL Register_52fa50(void* self) {
    char text[0x20];

    const unsigned name = ::nfs::frontend::FindOrFallback(
        At<unsigned char>(self, 0x2c) != 0u ? 0x96ca2471u : 0x3a64de21u);
    ::nfs::str::FormatIgnoringSize(text, 0x20,
                                   reinterpret_cast<const char*>(name),
                                   NFS_OBJ(bss_0091CA3C));

    TweakLiteral(At<void*>(self, 0x10), 0x242657ceu, NFS_AT(singleStringFormat),
                 reinterpret_cast<unsigned>(text));

    TweakHash(At<void*>(self, 0x10), 0x7ac3d0c9u,
              ::nfs::str::HashFormatted(
                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D864)),
                  NFS_OBJ(bss_0091CA3C)));
    TweakHash(At<void*>(self, 0x10), 0xb1f2748du,
              ::nfs::str::HashFormatted(
                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D748)),
                  NFS_OBJ(bss_0091CA3C)));
    TweakHash(At<void*>(self, 0x10), 0x27e1d6d8u,
              ::nfs::str::HashFormatted(
                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D848)),
                  NFS_OBJ(bss_0091CA3C)));
    TweakHash(At<void*>(self, 0x10), 0xcb5bf41au,
              ::nfs::str::HashFormatted(
                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D82C)),
                  NFS_OBJ(bss_0091CA3C)));
    TweakHash(At<void*>(self, 0x10), 0xa6f07bf3u,
              ::nfs::str::HashFormatted(
                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D80C)),
                  NFS_OBJ(bss_0091CA3C)));
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x00521a60, nfs::sweep26::PublishName_521a60);
NFS_DIAGNOSTIC_CODE(0x00521a60, nfs::sweep26::PublishName_521a60);
NFS_BIND_CODE(0x0052fa50, nfs::sweep26::Register_52fa50);
NFS_DIAGNOSTIC_CODE(0x0052fa50, nfs::sweep26::Register_52fa50);
