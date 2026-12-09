#include "game/audio/speech/scheduled_speech_event.h"
#include "game/containers/partition_sort.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/memory/byte_memory.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio
namespace nfs::shape14 {
void** NFS_THISCALL EraseWord(void* self, void** result, void* at);
}  // namespace nfs::shape14
namespace nfs::stl {
void NFS_THISCALL VectorFree_70b020(void* self);
}  // namespace nfs::stl
namespace nfs::sweep28 {
void** RemoveFirst_708e10(void** out, void** first, void** last, void* pred);
}  // namespace nfs::sweep28
namespace nfs::sweepK {
::nfs::audio::SpeechVectorOwnerPrefix* NFS_THISCALL AssignInner_7139a0(
    ::nfs::audio::SpeechVectorOwnerPrefix* self,
    const ::nfs::audio::SpeechVectorOwnerPrefix* source);
}  // namespace nfs::sweepK



// RunPendingRequests, zSpeech.obj.

// 0x00714000 -- one step of the pending-request queue.
//
// The queue is the vector prefix at 0x009933D0 (unknown word, first, last, end at
// 0x9933D0, 0x9933D4, 0x9933D8, 0x9933DC) and it holds pointers to request
// objects. This body sorts what is waiting, asks whether the request at the
// front may start now, and leaves the queue in one of four states. It answers
// `al` alone -- `mov al,0x1` at 0x007141A6 and 0x007142C0 against `xor al,al`
// at 0x00714260 -- so the answer is a bool: false only on the path that drops
// the front request.
//
// Three more vectors of the same shape stand next to it, and every one of them
// is reached by its own four words rather than by a name:
//
//     0x009933BC   the requests already running    (0x9933C0/C4/C8)
//     0x00993394   where the queue is parked       (0x993398/9C/A0)
//     0x009933A8   a second parking vector         (0x9933AC/B0/B4)
//
// 0x00993390 and 0x009933A4 are the objects those last two sit inside at +4,
// which is why 0x007139A0 takes the outer address and adds four itself.
//
// Convention: no arguments at all -- the deepest slot the body touches is
// [esp+0x38] of its own frame, which is the C++ exception state -- and a bare
// `ret` at 0x00714271, 0x007141B7 and 0x007142CD. cdecl.
//
// The SEH frame (`fs:0` at 0x00714000, the scope table at 0x00880098 and the
// state word the body moves between -1 and 0) unwinds the one CollectionHandle
// below on a throw. The module is built -fno-exceptions and reproduces none of
// it; the handle is released by hand on the single path that builds it, which
// is what the original does when nothing throws.
//
// Not attrib by evidence: the two attribute reads are incidental, and the
// helpers around them live at 0x0070xxxx and 0x004B1CE0 (audio). Placed here
// because the batch was cut by address; `make route` should be believed over
// this directory.

namespace nfs::attrib {
namespace {

// The shared inner vector prefix: one unknown word and three pointers.
// The original never establishes a value or allocator type for that word.
using WordVector = ::nfs::audio::SpeechWordVectorPrefix;

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr auto kPendingAt = NFS_DATA_LOCATION(bss_009933D0);  // the queue this body drains
constexpr auto kRunningAt = NFS_DATA_LOCATION(bss_009933BC);  // what is running now
constexpr auto kParkedAt = NFS_DATA_LOCATION(bss_00993390, 0x4);  // the vector inside 0x00993390
constexpr auto kSpareAt = NFS_DATA_LOCATION(bss_009933A8);  // the vector inside 0x009933A4

// The root object of the subsystem and the request it is playing: `esi` and
// `edi` at 0x0071405A and 0x00714060.
constexpr auto kRootAt = NFS_DATA_LOCATION(bss_00992230);
constexpr unsigned kCurrentAt   = 0x88u;
constexpr unsigned kRootFlagsAt = 0x28u;

// The byte the two requests are ranked by, at 0x007140F7 and 0x007140FA.
constexpr unsigned kRankAt = 0x3bu;

// The key the running request is looked up under, at 0x0071407A.
constexpr unsigned kLookupKeyAt = 0x8u;

// The sorting controller uses its named PartitionSort interface. The
// remaining provider boundaries below retain their existing transport.
//
//   PartitionSort::SortRequestWords                         cdecl3
//   0x004CB270  --                                          thiscall, `ret 0x4`
//   0x004B8880  HandleBindByKey<Lookup_4b8880>              thiscall, `ret 0xC`
//   0x00454810  Attrib_GetValuePtr                          thiscall, `ret 0x8`
//   0x006269B0  Attrib_DefaultValuePtr                      cdecl
//   0x0045A430  Attrib_HandleRelease                        thiscall, bare `ret`
//   0x007139A0  nfs::sweepK::AssignInner_7139a0             thiscall, `ret 0x4`
//   0x0070B020  nfs::stl::VectorFree_70b020                 thiscall, bare `ret`
//   0x006FEF90  --                                          cdecl
//   0x0070C600  --                                          cdecl
//   0x00713570  nfs::stl::Insert1<nfs::stl::Ins_713570>     thiscall, `ret 0xC`
//   0x0070AFB0  nfs::shape14::EraseWord                     thiscall, `ret 0x8`
//   0x00708E10  nfs::sweep28::RemoveFirst_708e10            cdecl
//   0x0070AFE0  nfs::stl::EraseRangeOut                     thiscall, `ret 0xC`
//   0x004CCAB0  nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister   thiscall, bare `ret`
//   0x004B1CE0  nfs::audio::ReleaseFromGlobal_4b1ce0        cdecl
//   0x007C4840  ::nfs::memory::Copy                        cdecl
//   0x00712040  nfs::stl::AssignVector_712040               thiscall, `ret 0x4`
//   0x005D0370  nfs::memory::FastMemFree                    thiscall, `ret 0xC`
using GetValueFn = void* NFS_THISCALL(void* owner, unsigned key, int index);
using DefaultValueFn = void*(unsigned size);
using ReleaseHandleFn = void NFS_THISCALL(CollectionHandle* self);
using AssignInnerFn = ::nfs::audio::SpeechVectorOwnerPrefix* NFS_THISCALL(
    ::nfs::audio::SpeechVectorOwnerPrefix* self,
    const ::nfs::audio::SpeechVectorOwnerPrefix* source);
using VectorFreeFn = void NFS_THISCALL(void* self);
using StartFn = int(void* request, int flag);
using Insert1Fn = void** NFS_THISCALL(void* self, void** result, void** where,
                                      void* const* value);
using EraseWordFn = void** NFS_THISCALL(void* self, void** result, void* at);
using RemoveFirstFn = void**(void** out, void** first, void** last, void* pred);
using EraseRangeFn = void** NFS_THISCALL(void* self, void** out, void** first,
                                         void** last);
using FreeObjectFn = void(void* request);
using AssignVectorFn = void* NFS_THISCALL(void* self, const void* right);

// 0x00714072 and its twin at 0x0071411E, asked before the queue is touched:
// does the running request let the front one in?
bool FrontMayInterrupt(void* current, void* front) {
    CollectionHandle handle;
    const unsigned collection_key = ::nfs::attrib::SpeechHashIDMap::Lookup(At<unsigned>(current, kLookupKeyAt));
    ::nfs::attrib::CollectionHandle::BindSpeech(&handle, collection_key);

    // 0xAECBB4AD is `interrupt`; 0x87930ED2 has no name in this image. Both
    // are bytes, and both fall back on the class default of size one.
    void* value = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(&handle, 0xaecbb4adu, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(1u);
    }
    const unsigned char interruptible = *static_cast<const unsigned char*>(value);

    value = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(&handle, 0x87930ed2u, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(1u);
    }
    bool take = *static_cast<const unsigned char*>(value) != 0;

    // 0x007140E0. Bit two of the root's flag word forces it.
    if (((At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kRootAt)), kRootFlagsAt) >> 2) & 1u) != 0u) {
        take = true;
    }

    // 0x007140EF. Ranked only when the running request says it may be cut
    // into, and the comparison is unsigned (`jbe` at 0x007140FD).
    if (interruptible != 0 &&
        At<unsigned char>(front, kRankAt) > At<unsigned char>(current, kRankAt)) {
        take = true;
    }

    ::nfs::Named<ReleaseHandleFn>(&::nfs::attrib::HandleRelease)(&handle);
    return take;
}

}  // namespace

bool RunPendingRequests_714000() {
    // 0x00714006 and 0x0071401E: an empty queue is not an error.
    if (Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).first == nullptr) {
        return true;
    }
    const unsigned count =
        static_cast<unsigned>(Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).last -
                              Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).first);
    if (count == 0u) {
        return true;
    }
    // 0x00714041. The recursion budget is the element count, as everywhere
    // else this sort is reached.
    if (count > 1u) {
        nfs::containers::PartitionSort::SortRequestWords(Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).first,
                                    Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).last,
                                    static_cast<int>(count));
    }

    // 0x00714051: the queue is asked for its head again, because the sort may
    // have moved the block.
    void** const begin = Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).first;
    void* const front = *begin;
    void* const current =
        At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRootAt)), kCurrentAt);

    // 0x00714074. With nothing running there is nothing to ask.
    if (current != nullptr && !FrontMayInterrupt(current, front)) {
        // 0x00714272. The whole queue is parked and then thrown away.
        ::nfs::CodeAt<AssignVectorFn>(0x00712040u)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kParkedAt)),
                                            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPendingAt)));
    } else {
        // 0x0071411E. A non-empty spare vector is moved into the parked one
        // and released.
        if (Global<WordVector>(NFS_LOCATION_ADDRESS(kSpareAt)).first != nullptr &&
            Global<WordVector>(NFS_LOCATION_ADDRESS(kSpareAt)).last != Global<WordVector>(NFS_LOCATION_ADDRESS(kSpareAt)).first) {
            ::nfs::Named<AssignInnerFn>(&::nfs::sweepK::AssignInner_7139a0)(
                reinterpret_cast<::nfs::audio::SpeechVectorOwnerPrefix*>(
                    NFS_AT(bss_00993390)),
                reinterpret_cast<const ::nfs::audio::SpeechVectorOwnerPrefix*>(
                    NFS_AT(bss_009933A4)));
            ::nfs::Named<VectorFreeFn>(&::nfs::stl::VectorFree_70b020)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSpareAt)));
        }

        // 0x0071414F.
        const int answer = ::nfs::CodeAt<StartFn>(0x006fef90u)(front, 0);

        if (answer == -5) {
            // 0x00714220. The request is dropped: released, freed, and lifted
            // out of the queue by moving the tail down over it.
            if (front != nullptr) {
                ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(front);
                ::nfs::Named<FreeObjectFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(front);
            }
            void** const tail = begin + 1;
            const unsigned bytes =
                static_cast<unsigned>(Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).last - tail) * 4u;
            ::nfs::memory::Copy(begin, tail, bytes);
            Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).last = Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt)).last - 1;
            return false;
        }

        // 0x00714163. Only -2 asks the second question, and only an answer
        // other than 2 parks the front request on its own.
        bool parked_alone = false;
        if (answer == -2) {
            parked_alone = ::nfs::CodeAt<StartFn>(0x0070c600u)(front, 1) != 2;
        }

        if (parked_alone) {
            // 0x00714178. The front request goes to the head of the parked
            // vector and comes out of the queue, which is left standing.
            void* result = nullptr;
            CodeAt<Insert1Fn>(0x00713570u)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kParkedAt)),
                                           &result,
                                           Global<WordVector>(NFS_LOCATION_ADDRESS(kParkedAt)).first,
                                           &front);
            void* erased = nullptr;
            ::nfs::Named<EraseWordFn>(&::nfs::shape14::EraseWord)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPendingAt)),
                                             &erased, begin);
            return true;
        }

        // 0x007141B8. Whatever the running vector holds that answers the
        // predicate at 0x007042D0 is taken out of it first.
        if (Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).first != nullptr &&
            Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).last != Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).first) {
            void* removed = nullptr;
            ::nfs::Named<RemoveFirstFn>(&::nfs::sweep28::RemoveFirst_708e10)(
                &removed, Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).first,
                Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).last,
                CodeAddress<void*>(0x007042d0u));
            void* erased = nullptr;
            ::nfs::CodeAt<EraseRangeFn>(0x0070afe0u)(
                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRunningAt)), &erased,
                static_cast<void**>(removed),
                Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).last);
        }

        // 0x00714209. The front request joins the running ones.
        void* result = nullptr;
        CodeAt<Insert1Fn>(0x00713570u)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRunningAt)),
                                       &result,
                                       Global<WordVector>(NFS_LOCATION_ADDRESS(kRunningAt)).first, &front);
    }

    // 0x00714283, the tail both arms above fall into: the queue's block goes
    // back to gFastMem it came from, and the three words are cleared.
    WordVector& pending = Global<WordVector>(NFS_LOCATION_ADDRESS(kPendingAt));
    if (pending.first != nullptr) {
        const unsigned bytes =
            static_cast<unsigned>(pending.end - pending.first) * 4u;
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                           pending.first, bytes, nullptr);
    }
    pending.first = nullptr;
    pending.last = nullptr;
    pending.end = nullptr;
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00714000, nfs::attrib::RunPendingRequests_714000);
NFS_DIAGNOSTIC_CODE(0x00714000, nfs::attrib::RunPendingRequests_714000);
