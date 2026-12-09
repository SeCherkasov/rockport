#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {

void* SlotOf_8293c0(int index);
}  // namespace nfs::audio



// 0x0082D0B0: a command record is given an object of its own, made by the
// manager that lives at 0x009C29AC, and the record's two parameter blocks are
// handed to it.
//
// The whole of the body stands between 0x00829410 and 0x00829450 -- the pair
// that takes and drops the registry guard, already restored in
// `audio/codec.cpp` as `AudioGroupRegistry::Acquire` and `AudioGroupRegistry::Release`. The
// early refusal at 0x0082D0BD leaves without dropping anything, which is right:
// on that path the guard was never taken.
//
// The one caller is 0x004BF6A0, and it settles what the two trailing arguments
// are: it pushes `0x0` and `0x3` as literals (0x004BF6F9, 0x004BF6FB) and keeps
// the answer in a table of its own (`mov [edi+esi*4+0x28],eax` on 0x004BF708).
// So the answer is the object that was made, and it is what `[ebp-0x4]` holds.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A real vtable: the original reads the object, then the table through it, then
// the slot (`mov edx,[ecx]; call [edx+0x??]`), so the object goes in ecx.
template <class Fn>
inline Fn* VirtualSlot(void* self, unsigned offset) {
    void* const table = *static_cast<void**>(self);
    return *reinterpret_cast<Fn**>(static_cast<char*>(table) + offset);
}

// 0x00829410 / 0x00829450 -- the registry guard, ours already.

// 0x0082E3E0 -- answers non-zero once the key names something live.

// 0x0082CAA0 -- the command record the key names, or nothing.

// 0x008298F0 and 0x008293C0 -- both are given the low byte of the record's
// first word. The first answers a rate, the second a slot pointer.
using SlotOfFn = void*(int index);

}  // namespace

// 0x0082D0B0, body 230 bytes, cdecl (bare `ret` on 0x0082D195), three stack
// arguments (`[ebp+0x8]`, `[ebp+0xc]`, `[ebp+0x10]`), answer in eax.
//
// Two details of the original are easy to lose and are kept deliberately.
//
// The first: the record's first word is read twice -- `mov eax,[esi]` on
// 0x0082D0F0 and `mov ecx,[esi]` on 0x0082D146 -- and both times masked to its
// low byte. Written as one local it would be one read, and the manager's own
// call sits between them.
//
// The second: the refusal on a negative answer (`jl 0x82d189` on 0x0082D121)
// goes to the same exit as everything else, and that exit returns `[ebp-0x4]`.
// The object was already made by then, so a negative answer still hands it
// back. Only the two `je` refusals above it answer nothing, and they answer
// nothing because the slot is still the nought written on 0x0082D0C6.
void* PATH_createstreamimp(unsigned key, int second, int third) {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return nullptr;
    }

    void* made = nullptr;

    if (::nfs::audio::AudioGroupRegistry::SelectForRequest(key) != 0) {
        void* const command = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
        if (command != nullptr) {
            const int rate = AudioGroupRegistry::LargestSpanRate(
                static_cast<int>(At<unsigned>(command, 0x0) & 0xffu));

            // The manager is the value of the global, not its address: the
            // original loads it (`mov ecx,ds:0x9c29ac`) and only then reads the
            // table through it. Four arguments on the stack, pushed in the
            // reverse of the order they are written here, and the callee takes
            // them off itself -- no `add esp` follows the call.
            void* const manager = NFS_OBJ(bss_009C29AC);
            const int answer =
                VirtualSlot<int NFS_THISCALL(void*, void**, int, int, int)>(
                    manager, 0x4)(manager, &made, second, third, rate);

            if (made != nullptr && answer >= 0) {
                At<void*>(command, 0x12c) = made;

                VirtualSlot<void NFS_THISCALL(void*, void*)>(made, 0x5c)(
                    made, &At<unsigned char>(command, 0xfc));
                VirtualSlot<void NFS_THISCALL(void*, void*)>(made, 0x60)(
                    made, &At<unsigned char>(command, 0x7c));

                VirtualSlot<void NFS_THISCALL(void*, void*)>(made, 0x4)(
                    made, ::nfs::Named<SlotOfFn>(&::nfs::audio::SlotOf_8293c0)(
                              static_cast<int>(At<unsigned>(command, 0x0) &
                                               0xffu)));

                // `movsx` on both bytes, so both are signed, and the product is
                // divided by a hundred: 0x51EB851F with `sar edx,0x5` on
                // 0x0082D179 is the magic-multiply form of that divide, and the
                // `shr eax,0x1f; add eax,edx` after it is its sign fixup.
                const int width = At<signed char>(command, 0x2);
                const int height = At<signed char>(command, 0x3);
                VirtualSlot<void NFS_THISCALL(void*, int)>(made, 0x30)(
                    made, (height * width) / 100);
            }
        }
    }

    ::nfs::audio::AudioGroupRegistry::Release();
    return made;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d0b0, nfs::audio::PATH_createstreamimp);
NFS_DIAGNOSTIC_CODE(0x0082d0b0, nfs::audio::PATH_createstreamimp);
