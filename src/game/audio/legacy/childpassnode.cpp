#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/channels/child_channel_group.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Pass, zEAXSound.obj.

// zEAXSound.obj: a node that hands a call on to every child.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Slot 0x0C of a child: thiscall, `ret 0xc` (no `add esp` after the call).
// The two floats travel as words: the original pushes them with `mov`/`push`
// and never loads them onto the register stack unless it scales them.
using Pass4a0740Fn = void NFS_THISCALL(void* self, unsigned first,
                                       unsigned second, unsigned third);

unsigned Bits_4a0740(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

}  // namespace

// 0x004A0740, 109 bytes. vtable_00895DF0[3]. The definition at +0x0C is
// read first; a node whose child table (+0x10) is still null resolves it
// (0x0048F320). With the byte at +0x14 set, both floats are scaled by the
// byte at +0x15 (`fild`, then one `fstp` each back into the argument slot).
// Then every child, from the last of the definition's count (word at +0x08,
// zero-extended; none when zero, `js` at 0x004A077E) down to the first,
// gets slot 0x0C with the two floats and the third word. thiscall, three
// stack words, `ret 0xc`.
void NFS_THISCALL Pass_4a0740(void* self, float first, float second,
                              unsigned third) {
    auto* const object = static_cast<::nfs::anim::ChildChannelGroup*>(self);
    void* const definition = At<void*>(self, 0xc);
    if (At<void*>(self, 0x10) == nullptr) {
        ::nfs::anim::ChildChannelGroup::Resolve(self);
    }
    unsigned firstBits;
    unsigned secondBits;
    __builtin_memcpy(&firstBits, &first, sizeof firstBits);
    __builtin_memcpy(&secondBits, &second, sizeof secondBits);
    if (object->field_14 != 0) {
        const long double scale = object->field_15;
        volatile float scaledFirst = first * scale;
        volatile float scaledSecond = scale * second;
        firstBits = Bits_4a0740(scaledFirst);
        secondBits = Bits_4a0740(scaledSecond);
    }
    for (int index = At<unsigned short>(definition, 0x8) - 1; index >= 0;
         --index) {
        void* const child = At<void**>(self, 0x10)[index];
        void* const table = At<void*>(child, 0x0);
        At<Pass4a0740Fn*>(table, 0xc)(child, firstBits, secondBits, third);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a0740, nfs::audio::Pass_4a0740);
NFS_DIAGNOSTIC_CODE(0x004a0740, nfs::audio::Pass_4a0740);
