#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/frontend/legacy/class_0089c814.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// 0x005213C0 -- the screen slot that puts the current profile name on a label,
// shortening it when it does not fit.
//
// It stands at slot 45 of vtable 0x0089C76C and has no direct caller, which is
// how every one of the update slots in this band is reached.
//
// Two widgets hang off the object: +0x2C, which is nudged unconditionally, and
// +0x30, which either carries the name or is nudged the same way when there is
// no name to carry. "Nudged" is the same five steps both times -- raise bit
// 0x400000 of the word at +0x1C, write a key into +0x60, tell the observer at
// 0x0091DD08 about the widget if there is one, and then rewrite +0x1C with bit
// 1 cleared and 0x400000 raised again. Only the key differs: 0x05B2B70F for
// the first widget and 0xBB298A80 for the second.
//
// The observer call is a real vtable call -- `mov ecx,ds:0x91DD08`,
// `mov eax,DWORD PTR [ecx]`, `call DWORD PTR [eax]` with the widget pushed --
// so the observer itself goes in ecx and the widget on the stack, and the
// callee cleans it: thiscall, slot 0.
//
// The name is the string that starts at +0xBC of the object at 0x0091CA68, and
// the global is re-read before each of the three times it is touched, exactly
// as the original re-reads it (0x005213FA, 0x00521458, 0x00521492). An empty
// name takes the second widget down the nudge path; a name of eighteen
// characters or fewer goes through "%s"; anything longer is copied eighteen
// characters into the sixty-four byte frame the original reserves, terminated
// by hand at [esp+0x32] before the call, and formatted through "%s...".

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Slot 0 of the observer's own table: the observer, then the widget.
using ObserveFn = void NFS_THISCALL(void* self, void* widget);

// 0x00515D70 -- the label's printf. cdecl and variadic; it drops out early
// when the widget is null or its +0x64 is, and hands the rest to 0x00515D20.
using PublishFn = void*(void* widget, const char* format, ...);

// The name the profile carries, read out of the global the way the original
// reads it: the value of 0x0091CA68 plus 0xBC.
char* ProfileName() {
    return reinterpret_cast<char*>(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CA68)) + 0xbcu);
}

// The five steps both widgets go through, with the key as the only difference.
void Nudge(void* widget, unsigned key) {
    At<unsigned>(widget, 0x1c) |= 0x400000u;
    At<unsigned>(widget, 0x60) = key;

    void* const observer = NFS_OBJ(bss_0091DD08);
    if (observer != nullptr) {
        reinterpret_cast<ObserveFn**>(*static_cast<void**>(observer))[0](
            observer, widget);
    }

    At<unsigned>(widget, 0x1c) =
        (At<unsigned>(widget, 0x1c) & ~2u) | 0x400000u;
}

}  // namespace

// 0x005213C0, 246 bytes, thiscall: the `ret` is bare and the only base the
// body reads fields off is ecx, so there are no stack arguments at all.
void NFS_THISCALL ShowProfileName(void* self) {
    auto* const obj = static_cast<nfs::frontend::Class_0089C814*>(self);
    void* const first = obj->field_2c;
    if (first != nullptr) {
        Nudge(first, 0x05b2b70fu);
    }

    if (*ProfileName() == '\0') {
        void* const second = obj->field_30;
        if (second == nullptr) {
            return;
        }
        Nudge(second, 0xbb298a80u);
        return;
    }

    if (static_cast<int>(::nfs::str::Length(ProfileName())) > 0x12) {
        char clipped[0x40];
        ::nfs::str::CopyN(clipped, ProfileName(), 0x12u);
        clipped[0x12] = '\0';
        ::nfs::frontend::FEString::Format(obj->field_30,
                                           reinterpret_cast<const char*>(
                                               NFS_AT(rdata_0089C84C)),  // "%s..."
                                           clipped);
        return;
    }

    ::nfs::frontend::FEString::Format(
        obj->field_30,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),  // "%s"
        ProfileName());
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005213c0, nfs::frontend::ShowProfileName);
NFS_DIAGNOSTIC_CODE(0x005213c0, nfs::frontend::ShowProfileName);
