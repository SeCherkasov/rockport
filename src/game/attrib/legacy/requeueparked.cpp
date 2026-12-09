#include "game/memory/pools/fast_memory.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/byte_memory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "game/audio/speech/speech_request_batch.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

#include "game/memory/legacy/memory.h"

namespace nfs::attrib {
bool RunPendingRequests_714000();;
using RunPendingRequests_714000Fn = bool();;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
int TryInterrupt_70cc30(void* subject);
}  // namespace nfs::attrib
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio



// 0x00714410, 690 bytes, 214 instructions. cdecl, bare `ret` at 0x007146C1,
// and no arguments at all: the deepest slot the body touches is [esp+0x44] of
// its own frame, which is the C++ exception state word. Three callers:
// 0x004D0610, 0x0062B180 and 0x00721560.
//
// The frame. Entry esp is E; `push -1`, `push 0x8800C0`, `push fs:0`,
// `sub esp,0x2C` and four register pushes put esp at S = E-0x48, and the
// epilogue agrees: `mov ecx,[esp+0x3c]` reads S+0x3C = E-0xC, the saved fs:0.
//
//   S+0x10   the one word the vector calls below take the address of. It is
//            reloaded before every one of them (0x0071447A and 0x00714578).
//   S+0x14   a class descriptor, 0x008B2640, written once at 0x00714440 and
//            read by nothing. In the image that address holds three code
//            pointers -- 0x00713970, 0x00713B00, 0x007146F0 -- followed by
//            the inline name "PlayStart", the same shape as the descriptor
//            0x006211D0 plants. It is an inlined constructor of a stack
//            object the body never uses, so it is left out here rather than
//            transcribed as a write nobody reads.
//   S+0x18   a local vector of four words: one unknown word,
//            then first, last and end at S+0x1C, S+0x20 and S+0x24. Only the
//            three pointers are ever touched, and the original leaves the
//            unknown word standing as it found it.
//   S+0x28   a CollectionHandle, 0x14 bytes, running up to S+0x3C.
//
// The globals are the four-word vectors `attrib/band714000.cpp` already names:
//
//     0x00993394   where requests are parked   (first/last/end 0x993398/9C/A0)
//     0x009933A8   the second parking vector   (0x9933AC/B0/B4)
//     0x009933D0   the pending queue           (0x9933D4/D8/DC)
//
// What the body does, in three parts.
//
// One (0x0071444C..0x00714516). While the parked vector is not empty, take
// its FRONT entry -- the cursor is re-read out of 0x00993398 on every turn --
// ask 0x0070CC30 what class it is, and hand it on: 0 goes to the second
// parking vector, 1 to the pending queue, 4 to the local vector at S+0x18,
// and anything else is torn down by 0x004CCAB0 and given back by 0x004B1CE0.
// Then the front slot is closed over with the image's own memmove at
// 0x007C4840 and the end word drops by one. The parked storage is handed back
// to the pool afterwards -- measured to the CAPACITY word at 0x009933A0, not
// to the end -- and all three words are cleared.
//
// Two (0x0071453C..0x0071467D). Walk what part one put into the local vector.
// 0x0070C600 is asked about each entry with the flag 1; answer 2 means the
// entry is dropped -- closed over, torn down, given back -- and anything else
// asks the `interrupt` attribute (0xAECBB4AD out of data/hash_names.txt) of
// the collection the entry's +0x08 keys, defaulting to one byte from
// Attrib_DefaultValuePtr when the collection has no such attribute. A zero
// byte puts the entry at the FRONT of the parked vector (0x00710670 inserts
// one word before 0x00993398), a non-zero byte puts it on the pending queue.
// The handle is released on both arms. The local storage then goes back to
// the pool and its three words are cleared.
//
// The cursor advances by one slot on BOTH arms, the dropping one included --
// `jmp 0x714641` from 0x007145C4 lands on `add edi,0x4`, not above it -- so
// whatever the memmove pulled into the hole is stepped over. That is what the
// original does, and it is the opposite of what its sibling 0x007142D0 does
// with the same shape of erase.
//
// Three (0x0071467F..0x007146AF). 0x007142D0 drains the pending list and
// 0x00714000 is asked for one step at a time until it answers true. Only then
// is the local storage freed on the paths that jumped straight here -- the
// two refusals at 0x00714550 and 0x0071455F, which reach the tail with the
// local vector still holding its allocation.
//
// Two refusals stand at the head and belong to the body: 0x00714454 refuses
// when 0x00993398 is nought, and 0x00714469 when the parked span is empty;
// both are `cmp ...,edx` against an edx the body zeroed at 0x00714432, and
// both take the whole thing straight to part three.
//
// The MSVC exception frame -- the scope table at 0x008800C0 and the state
// word the body moves between -1, 0 and 1 at S+0x44 -- is not reproduced; the
// module is built -fno-exceptions and the one handle below is released by
// hand on the single path that binds it, which is what the original does when
// nothing throws.

namespace nfs::attrib {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The same inner prefix as the physical speech records. Its first word
// remains unknown and is left uninitialized by this body.
using WordVector = ::nfs::audio::SpeechWordVectorPrefix;

inline constexpr auto kParkedAt = NFS_DATA_LOCATION(bss_00993390, 0x4);
inline constexpr auto kParkedFirst = NFS_DATA_LOCATION(bss_00993390, 0x8);
inline constexpr auto kParkedLast = NFS_DATA_LOCATION(bss_00993390, 0xc);
inline constexpr auto kParkedEnd = NFS_DATA_LOCATION(bss_00993390, 0x10);
inline constexpr auto kSpareAt = NFS_DATA_LOCATION(bss_009933A8);
inline constexpr auto kPendingAt = NFS_DATA_LOCATION(bss_009933D0);
inline constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);

// The attribute the second walk reads: `interrupt`.
inline constexpr unsigned kInterruptKey = 0xaecbb4adu;

// Everything reached by address, with the convention taken from the target
// and not from the call site.
//
//   0x0070CC30  --                                          cdecl, one word
//   0x0070C600  --                                          cdecl, two words
//   0x004CB270  --                                          thiscall, `ret 0x4`
//   0x007136E0  nfs::stl::PushBack<nfs::stl::Push_7136e0>   thiscall, `ret 0x4`
//   0x00710670  nfs::stl::InsertN<nfs::stl::Ops_710670>     thiscall, `ret 0xC`
//   0x007C4840  ::nfs::memory::Copy                        cdecl
//   0x005D0370  nfs::memory::FastMemFree                    thiscall, `ret 0xC`
//   0x004CCAB0  nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister   thiscall, bare `ret`
//   0x004B1CE0  nfs::audio::ReleaseFromGlobal_4b1ce0        cdecl
//   0x004B8880  HandleBindByKey<Lookup_4b8880>              thiscall, `ret 0xC`
//   0x007142D0  nfs::audio::SpeechRequestBatch::Drain        cdecl
//   0x00714000  nfs::attrib::RunPendingRequests_714000      cdecl
using ClassifyFn = int(void* entry);
using StartFn = int(void* entry, int flag);
using PushBackFn = void NFS_THISCALL(void* list, void* const* value);
using InsertFn = void NFS_THISCALL(void* list, void* where, int count,
                                   void* const* value);
using GiveBackFn = void(void* entry);
using StepFn = bool ();

// The byte count the original builds for every one of its three erases and
// two frees: the span in slots, put back into bytes.
inline unsigned SpanBytes(const void* from, const void* to) {
    const int slots = static_cast<int>(
                          static_cast<const unsigned char*>(from) -
                          static_cast<const unsigned char*>(to)) >> 2;
    return static_cast<unsigned>(slots) << 2;
}

}  // namespace

void RedistributeRequests_714410() {
    // S+0x10: what the vector calls are handed the address of.
    void* value = nullptr;

    // S+0x18. The unknown word is left as the original leaves it.
    WordVector taken;
    taken.first = nullptr;
    taken.last = nullptr;
    taken.end = nullptr;

    // The mirrors the original keeps in registers: ebx, ebp and edi.
    void** first = nullptr;
    void** last = nullptr;
    void** capacity = nullptr;

    void** cursor = Global<void**>(NFS_LOCATION_ADDRESS(kParkedFirst));
    if (cursor != nullptr &&
        SpanBytes(Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast)), cursor) != 0u) {
        if (cursor != Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast))) {
            for (;;) {
                void* const entry = *cursor;
                value = entry;

                const int kind =
                    ::nfs::Named<ClassifyFn>(&::nfs::attrib::TryInterrupt_70cc30)(entry);
                if (kind == 0) {
                    ::nfs::CodeAt<PushBackFn>(0x007136e0u)(
                        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSpareAt)), &value);
                } else if (kind == 1) {
                    ::nfs::CodeAt<PushBackFn>(0x007136e0u)(
                        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPendingAt)), &value);
                } else if (kind == 4) {
                    ::nfs::CodeAt<PushBackFn>(0x007136e0u)(&taken, &value);
                    last = taken.last;
                    first = taken.first;
                } else if (entry != nullptr) {
                    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(entry);
                    ::nfs::Named<GiveBackFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(entry);
                }

                // Close the front slot over and drop the end word.
                void** const next = cursor + 1;
                ::nfs::memory::Copy(
                    cursor, next, SpanBytes(Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast)), next));
                void** const shrunk = Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast)) - 1;
                cursor = Global<void**>(NFS_LOCATION_ADDRESS(kParkedFirst));
                Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast)) = shrunk;
                if (cursor == shrunk) {
                    break;
                }
            }
            capacity = taken.end;
        }

        if (cursor != nullptr) {
            ::nfs::memory::FastMemFree(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), cursor,
                SpanBytes(Global<void**>(NFS_LOCATION_ADDRESS(kParkedEnd)), cursor), nullptr);
        }
        Global<void**>(NFS_LOCATION_ADDRESS(kParkedFirst)) = nullptr;
        Global<void**>(NFS_LOCATION_ADDRESS(kParkedLast)) = nullptr;
        Global<void**>(NFS_LOCATION_ADDRESS(kParkedEnd)) = nullptr;

        if (first != nullptr && SpanBytes(last, first) != 0u) {
            if (first != last) {
                void** walk = first;
                for (;;) {
                    void* const entry = *walk;
                    value = entry;

                    if (::nfs::CodeAt<StartFn>(0x0070c600u)(entry, 1) == 2) {
                        void** const next = walk + 1;
                        ::nfs::memory::Copy(
                            walk, next, SpanBytes(last, next));
                        last = last - 1;
                        taken.last = last;
                        if (entry != nullptr) {
                            ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(entry);
                            ::nfs::Named<GiveBackFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(entry);
                        }
                    } else {
                        const unsigned collection =
                            SpeechHashIDMap::Lookup(At<unsigned>(entry, 0x08));

                        CollectionHandle handle;
                        CollectionHandle::BindSpeech(&handle, collection);

                        void* answer = handle.ValuePointer(kInterruptKey, 0);
                        if (answer == nullptr) {
                            answer = DefaultValuePtr(1);
                        }
                        if (*static_cast<const unsigned char*>(answer) == 0u) {
                            ::nfs::CodeAt<InsertFn>(0x00710670u)(
                                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kParkedAt)),
                                Global<void*>(NFS_LOCATION_ADDRESS(kParkedFirst)), 1, &value);
                        } else {
                            ::nfs::CodeAt<PushBackFn>(0x007136e0u)(
                                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPendingAt)), &value);
                        }
                        HandleRelease(&handle);
                    }

                    // Both arms advance, the dropping one included.
                    ++walk;
                    if (walk == last) {
                        break;
                    }
                }
                first = taken.first;
            }

            ::nfs::memory::FastMemFree(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), first,
                SpanBytes(taken.end, first), nullptr);
            taken.first = nullptr;
            taken.last = nullptr;
            taken.end = nullptr;
            first = nullptr;
            capacity = nullptr;
        }
    }

    ::nfs::audio::SpeechRequestBatch::Drain();
    while (::nfs::Named<::nfs::attrib::RunPendingRequests_714000Fn>(&::nfs::attrib::RunPendingRequests_714000)() == 0u) {
    }

    if (first != nullptr) {
        ::nfs::memory::FastMemFree(
            reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), first,
            SpanBytes(capacity, first), nullptr);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00714410, nfs::attrib::RedistributeRequests_714410);
NFS_DIAGNOSTIC_CODE(0x00714410, nfs::attrib::RedistributeRequests_714410);
