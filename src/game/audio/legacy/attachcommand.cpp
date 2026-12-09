#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {

void* SlotOf_8293c0(int index);
}  // namespace nfs::audio



// 0x0082D2B0, 241 bytes, cdecl with one incoming word and a bare `ret`. The
// database found it by padding and knows no caller. The answer is the object
// the body made, or null: `mov eax,[ebp-0x4]` at 0x0082D399, and the early
// exit at 0x0082D2BD carries out the zero 0x00829410 just answered.
//
// One command, named by its key, is given a device object.
//
// Everything happens under the registry guard -- 0x00829410 in, 0x00829450
// out -- and a guard that could not be taken does nothing at all. Then the
// key has to activate something (0x0082E3E0) and name a command
// (0x0082CAA0); either failing drops straight to the release, and the answer
// is the null the local was set to at 0x0082D2C6.
//
// The device comes from the factory whose pointer sits at 0x009C29AC. That is
// two dereferences -- `mov ecx,ds:0x9C29AC` then `mov eax,[ecx]` -- so the
// table is a real vtable and the factory goes in ecx; slot +0x08 takes the
// address of the local and the word at +0x130 of the command. A factory that
// answers nothing leaves the local null and the body with it.
//
// What is then wired up:
//   * the low fifteen bits of the command's +0x08 take the low fifteen of the
//     word at +0x10 of the group at 0x009C2964. The original spells the
//     masked insert as three exclusive ors (0x0082D31F), which is the same
//     thing; codec.cpp says so of 0x00829100 as well;
//   * +0x12C of the command points at the device;
//   * the device's vtable slots +0x5C and +0x60 are handed the ADDRESSES of
//     the command's +0xFC and +0x7C -- `lea edx,[esi+0xfc]` at 0x0082D33C,
//     an address and not a field read;
//   * slot +0x04 gets whatever 0x008293C0 answers for the low byte of the
//     command's first word;
//   * slot +0x30 gets the product of the two signed bytes at +0x02 and +0x03
//     divided by a hundred. The division is the usual `imul 0x51EB851F; sar
//     edx,5` with the sign fold.
//
// Each of those four is a thiscall on the device with one stack word: `mov
// ecx,[ebp-0x4]` before every one of them.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// The factory's slot +0x08: thiscall, two stack words.
using MakeFn = void NFS_THISCALL(void* self, void** answer, unsigned index);

// The device's slots: thiscall, one stack word each.
using TakeAddressFn = void NFS_THISCALL(void* self, void* field);
using TakeSlotFn = void NFS_THISCALL(void* self, void* slot);
using TakeValueFn = void NFS_THISCALL(void* self, int value);

// 0x00829410 and 0x00829450, ours since audio/codec.cpp: cdecl, no words.

// 0x0082E3E0, AudioGroupRegistry selection: cdecl, one word.

// 0x0082CAA0 and 0x008293C0, ours since audio/findbyfield10.cpp: cdecl, one
// word.
using SlotOfFn = void*(int index);

}  // namespace

void* AttachCommandDevice_82d2b0(unsigned key) {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return nullptr;
    }

    void* made = nullptr;

    if (::nfs::audio::AudioGroupRegistry::SelectForRequest(key) != 0) {
        void* const command = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
        if (command != nullptr) {
            void* const factory = NFS_OBJ(bss_009C29AC);
            reinterpret_cast<MakeFn*>(VtableOf(factory)[0x8 / 4])(
                factory, &made, At<unsigned short>(command, 0x130));

            if (made != nullptr) {
                const unsigned wanted =
                    At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x10);
                unsigned& word = At<unsigned>(command, 0x8);
                word = (word & ~0x7fffu) | (wanted & 0x7fffu);

                At<void*>(command, 0x12c) = made;

                reinterpret_cast<TakeAddressFn*>(VtableOf(made)[0x5c / 4])(
                    made, &At<unsigned char>(command, 0xfc));
                reinterpret_cast<TakeAddressFn*>(VtableOf(made)[0x60 / 4])(
                    made, &At<unsigned char>(command, 0x7c));

                reinterpret_cast<TakeSlotFn*>(VtableOf(made)[0x4 / 4])(
                    made, ::nfs::Named<SlotOfFn>(&::nfs::audio::SlotOf_8293c0)(
                              static_cast<int>(At<unsigned>(command, 0) &
                                               0xffu)));

                const int first = At<signed char>(command, 0x2);
                const int second = At<signed char>(command, 0x3);
                reinterpret_cast<TakeValueFn*>(VtableOf(made)[0x30 / 4])(
                    made, second * first / 100);
            }
        }
    }

    ::nfs::audio::AudioGroupRegistry::Release();
    return made;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d2b0, nfs::audio::AttachCommandDevice_82d2b0);
NFS_DIAGNOSTIC_CODE(0x0082d2b0, nfs::audio::AttachCommandDevice_82d2b0);
