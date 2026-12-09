#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio



// ReleaseVectorTable, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004CCAB0 -- thiscall, no stack arguments, `ret`.
// 0x004B1CE0 -- cdecl, one argument, `ret`.
using ReleaseFn = void(void* block);
// 0x005D0370 FastMem_Free -- thiscall, three stack arguments, `ret 0xC`.

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070E570 -- empty the four vectors of the table at 0x00993398 and the one
// standalone vector after them.
//
// cdecl, no arguments, `ret`.
//
// The table's entries are 0x14 bytes, and the native bound at 0x009933E8
// excludes the separate list stored there. Each entry is a vector of pointers:
// begin at +0x00, end at +0x04,
// capacity end at +0x08. Every element that is not null is torn down and
// given back, and then the block itself goes back to the pool at 0x00925B30
// with the size the capacity says.
//
// The guard is written twice over in the original: first the begin against
// null, then the element count against zero **unsigned**, and only then the
// walk, which tests begin against end again. All three are kept -- an entry
// whose begin equals its end still has its block freed and its three words
// cleared, and that only happens because the count test is unsigned.
//
// The standalone vector at 0x00993C4C holds records of 0x2C bytes, and its
// size is recovered by dividing the span by 44 and multiplying back -- the
// original does it with the reciprocal 0x2E8BA2E9 and a signed correction, so
// the division here is signed too.
// ---------------------------------------------------------------------------
void ReleaseVectorTable_70e570() {
    for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
        auto* const entry = ::nfs::OpaqueAt<>(SpeechCodeGroupFirstSlot(index));
        void** const begin = SpeechVectorAtFirst(entry).first;
        if (begin != nullptr &&
            static_cast<unsigned>(SpeechSignedByteSpan(SpeechVectorAtFirst(entry).last, begin) >> 2) > 0u) {
            void** walk = begin;
            while (walk != SpeechVectorAtFirst(entry).last) {
                void* const item = *walk;
                if (item != nullptr) {
                    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(item);
                    ::nfs::Named<ReleaseFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(item);
                }
                walk = SpeechNextWord(walk);
            }
            void** const held = SpeechVectorAtFirst(entry).first;
            if (held != nullptr) {
                const unsigned bytes = SpeechWholeWordBytes(
                    SpeechVectorAtFirst(entry).end, held);
                ::nfs::memory::FastMemFree(
                    ::nfs::memory::kFastMem, held, bytes, nullptr);
            }
            SpeechVectorAtFirst(entry).first = nullptr;
            SpeechVectorAtFirst(entry).last = nullptr;
            SpeechVectorAtFirst(entry).end = nullptr;
        }
    }

    unsigned char* const records = Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08)));
    if (records != nullptr) {
        const int span =
            SpeechSignedByteSpan(Global<unsigned char*>(NFS_AT(bss_00993C44, 0x10)), records);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, records,
            static_cast<unsigned>(span / 44 * 44), nullptr);
    }
    NFS_OBJ(bss_00993C44, .field_08) = nullptr;
    NFS_OBJ(bss_00993C44, .field_0C) = nullptr;
    Global<void*>(NFS_AT(bss_00993C44, 0x10)) = nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070e570, nfs::audio::ReleaseVectorTable_70e570);
NFS_DIAGNOSTIC_CODE(0x0070e570, nfs::audio::ReleaseVectorTable_70e570);
