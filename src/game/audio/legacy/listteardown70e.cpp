#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/memory/byte_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio


// 0x0070E6B0 -- take one object's two owned things apart.
//
// The body is four unrelated pieces run in order:
//
//   * if +0x2C holds something and 0x004B21B0 says yes about the four bytes
//     past it, hand those same four bytes to 0x004B2210;
//   * squeeze the vector at +0x7C..+0x84 -- 0x00706B20 finds the first entry
//     the test at 0x0070E680 answers about, 0x00706B60 compacts the rest over
//     it, and what is left over is erased by the `vector::erase(mid, end())`
//     shape MSVC writes out in full: a `memmove` of `end - end` bytes -- that
//     is, of none -- followed by `end = mid`;
//   * walk what is left of the vector and clear the byte at +0x18 of every
//     entry that is not null. The walk re-reads the vector's own begin and end
//     on every turn, which is why it is written as a loop over the object
//     rather than over a pair of cursors held in registers;
//   * hand the vector's block back to gFastMem at 0x00925B30 -- the block came
//     from there, and the size it is given back with is the capacity, +0x84
//     minus +0x7C -- clear the three cursors, take +0x88 apart through
//     0x004CCAB0 and 0x004B1CE0, and clear bits 2, 3 and 4 of the flags at
//     +0x28 (`and 0xFFFFFFE3`).
//
// 0x0070E680 is a code address handed to both vector helpers as the test to
// apply; it is passed, not called, so it stays a literal here.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using ActFn = void NFS_THISCALL(void* object);

// 0x00706B20 -- cdecl of four; answers a pointer to the iterator it wrote,
// and the original reads the iterator back through that pointer.
using FindFn = void**(void** result, void* first, void* last, void* test);
// 0x00706B60 -- cdecl of five.
using CompactFn = void(void** result, void* next, void* last, void* destination,
                       void* test);
// 0x007C4840 -- memmove, cdecl of three, answers its destination.
// 0x005D0370 -- FastMem_Free, `ret 0xC`, the pool in ecx.
// 0x004B1CE0 -- cdecl of one.
using DisposeFn = void(void* object);

}  // namespace

// 0x0070E6B0, 313 bytes. thiscall, bare `ret`, no stack arguments.
void NFS_THISCALL TearDown_70e6b0(void* self) {
    void* const owned = At<void*>(self, 0x2c);
    if (owned != nullptr) {
        void* const inner = static_cast<unsigned char*>(owned) + 4;
        if (reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(inner)->IsPlaying() != 0u) {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(At<void*>(self, 0x2c)) + 4)->Stop();
        }
    }

    void* const test = CodeAddress<void*>(0x0070e680u);

    unsigned char* begin = At<unsigned char*>(self, 0x7c);
    if (begin != nullptr &&
        static_cast<unsigned>(At<unsigned char*>(self, 0x80) - begin) >> 2 !=
            0u) {
        unsigned char* const last = At<unsigned char*>(self, 0x80);

        void* found = nullptr;
        found = *::nfs::CodeAt<FindFn>(0x00706b20u)(
            reinterpret_cast<void**>(&found), begin, last, test);

        void* mid;
        if (found == last) {
            mid = found;
        } else {
            void* answer = nullptr;
            ::nfs::CodeAt<CompactFn>(0x00706b60u)(
                reinterpret_cast<void**>(&answer),
                static_cast<unsigned char*>(found) + 4, last, found, test);
            mid = answer;
        }

        unsigned char* const end = At<unsigned char*>(self, 0x80);
        if (mid != end) {
            // erase(mid, end()): the tail that is copied down is `end - end`
            // bytes long, which is none, and the new end is where the copy
            // landed.
            // `(end - end) >> 2` scaled back by four: the original computes
            // the tail length this way and it is zero by construction.
            const unsigned bytes = 0u;
            void* const moved =
                ::nfs::memory::Copy(mid, end, bytes);
            ::nfs::StoreWord(self, 0x80,
                             static_cast<unsigned char*>(moved) + bytes);
        }

        for (unsigned index = 0u;; ++index) {
            unsigned char* const from = At<unsigned char*>(self, 0x7c);
            if (from == nullptr) {
                break;
            }
            const unsigned size =
                static_cast<unsigned>(At<unsigned char*>(self, 0x80) - from) >>
                2;
            if (index >= size) {
                break;
            }
            void* const entry = reinterpret_cast<void**>(from)[index];
            if (entry != nullptr) {
                At<unsigned char>(entry, 0x18) = 0u;
            }
        }
    }

    unsigned char* const block = At<unsigned char*>(self, 0x7c);
    if (block != nullptr) {
        const unsigned capacity =
            static_cast<unsigned>(At<unsigned char*>(self, 0x84) - block) >> 2;
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                           block, capacity * 4u, nullptr);
    }
    At<void*>(self, 0x7c) = nullptr;
    At<void*>(self, 0x80) = nullptr;
    At<void*>(self, 0x84) = nullptr;

    void* const extra = At<void*>(self, 0x88);
    if (extra != nullptr) {
        ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(extra);
        ::nfs::Named<DisposeFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(extra);
    }
    const unsigned flags = At<unsigned>(self, 0x28) & 0xffffffe3u;
    At<void*>(self, 0x88) = nullptr;
    At<unsigned>(self, 0x28) = flags;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070e6b0, nfs::audio::TearDown_70e6b0);
NFS_DIAGNOSTIC_CODE(0x0070e6b0, nfs::audio::TearDown_70e6b0);
