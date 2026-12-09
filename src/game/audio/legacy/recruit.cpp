#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/legacy/soundai.h"
#include "game/containers/linked_list.h"
#include "game/memory/byte_memory.h"
#include "game/memory/pools/slotpool.h"
#include "game/attrib/instances/attrib.h"
#include "core/fill.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ListIncsize(void* self, unsigned count);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Pursuit bodies between 0x00713310 and 0x0071FEB1: the choice of the
// lead cop, the swap of roles between two pursuers, and the passes of the
// speech flow that recruit, pace and answer them.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using PlainFn = void NFS_THISCALL(void* self);

// The count 0x00712180 is asked to reserve: the eight-byte pursuer entries
// at +0x5C of the sound AI, none while +0x5C is null.
unsigned Pursuers(void* ai) {
    const unsigned first = At<unsigned>(ai, 0x5c);
    if (first == 0u) {
        return 0u;
    }
    return static_cast<unsigned>(
        static_cast<int>(At<unsigned>(ai, 0x60) - first) >> 3);
}

// The words between two pointers, counted as the original does: the byte
// distance shifted right by two as a signed number.
unsigned Words(void* const* first, void* const* last) {
    return static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<const unsigned char*>(last) -
                         reinterpret_cast<const unsigned char*>(first)) >> 2);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071F860, 556 bytes. thiscall, bare `ret`; answers a cop. The first
// pursuer at +0x5C whose slots +0x1A0 and +0x60 both answer zero is the
// answer. Otherwise the listener behind 0x0092D87C (null when 0x0092D884
// is clear) is walked through slot +0x4, the 0x004040E0 interface and its
// 0x00403700 interface, whose slot +0x48 runs.
//
// The first queued word at +0x6C between 3 and 8 leaves the queue
// (0x007C4840); none, or a negative one, answers null. Otherwise a block
// from the slot pool at +0x238 of the speech AI (0x00465FD0, while its
// +0x18 and +0x2C differ), or else the word at 0x00911FBC, is built by
// 0x00707900 from the word, 0, 2 and the kind 2 record of 0x0071D730.
// The cop's slot +0x1C0 takes the pursuer count, 0x004CF6B0 files it
// under 0 at +0x58, and the word joins the list behind 0x009922CC unless
// already there (0x00705EF0 and 0x0070FB20). +0x100 holds the cop and its
// slot +0x54 runs.
void* NFS_THISCALL Recruit_71f860(void* self) {
    using FlagFn = unsigned char NFS_THISCALL(void* self);
    using ObjectFn = void* NFS_THISCALL(void* self);
    using FindFn = void* NFS_THISCALL(void* self, unsigned key);
    using BuildFn = void* NFS_THISCALL(void* self, int key, int second,
                                       int third, unsigned record);
    using CountFn = void NFS_THISCALL(void* self, unsigned count);
    using FileFn = void NFS_THISCALL(void* self, int key, void* cop);
    using GrowFn = void NFS_THISCALL(void* self, unsigned count);
    for (unsigned char* entry = At<unsigned char*>(self, 0x5c);
         entry != At<unsigned char*>(self, 0x60); entry += 8) {
        void* const cop = At<void*>(entry, 0x4);
        if (Slot<FlagFn>(cop, 0x1a0)(cop) == 0 &&
            Slot<FlagFn>(cop, 0x60)(cop) == 0) {
            return cop;
        }
    }
    // The original walks a missing listener as it is; the barrier keeps
    // GCC from folding the null branch away.
    void* const listener = ::nfs::Opaque(
        Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u ? *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
                                            : nullptr);
    void* const inner = Slot<ObjectFn>(listener, 0x4)(listener);
    void* const outer = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(inner, 0x4), CodeAddress(0x004040e0u));
    void* const probe = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(outer, 0x4), CodeAddress(0x00403700u));
    Slot<PlainFn>(probe, 0x48)(probe);
    int* const first = At<int*>(self, 0x6c);
    if (first == nullptr || Words(reinterpret_cast<void**>(first),
                                  At<void**>(self, 0x70)) == 0u) {
        return nullptr;
    }
    int* at = first;
    while (true) {
        if (!(at < At<int*>(self, 0x70))) {
            return nullptr;
        }
        const int word = *at;
        if (word == 3 || word == 4 || word == 5 || word == 6 || word == 7 ||
            word == 8) {
            break;
        }
        ++at;
    }
    int* const end = At<int*>(self, 0x70);
    int key = *at;
    ::nfs::memory::Copy(
        at, at + 1,
        Words(reinterpret_cast<void**>(at + 1),
              reinterpret_cast<void**>(end)) * 4u);
    At<int*>(self, 0x70) -= 1;
    if (key < 0) {
        return nullptr;
    }
    const unsigned record = SoundAI::TakeSpeechRecord(static_cast<SoundAI*>(self), 2);
    void* block;
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai != nullptr &&
        At<int>(At<void*>(ai, 0x238), 0x18) !=
            At<int>(At<void*>(ai, 0x238), 0x2c)) {
        block = static_cast<::nfs::memory::SlotPool*>(At<void*>(ai, 0x238))
                    ->AllocateChain(1, nullptr);
    } else {
        block = NFS_OBJ(bss_00911FBC, .field_00);
    }
    void* const cop = block != nullptr
                          ? ::nfs::CodeAt<BuildFn>(0x00707900u)(
                                block, key, 0, 2, record)
                          : nullptr;
    Slot<CountFn>(cop, 0x1c0)(cop, Pursuers(self));
    ::nfs::CodeAt<FileFn>(0x004cf6b0u)(static_cast<unsigned char*>(self) + 0x58,
                                       0, cop);
    void* const list = ::nfs::audio::SharedSpeechCache().speakers;
    if (list != nullptr) {
        void* const head = At<void*>(list, 0x4);
        bool known = false;
        for (void* node = At<void*>(head, 0x0); node != head;
             node = At<void*>(node, 0x0)) {
            if (At<int>(node, 0x8) == key) {
                known = true;
                break;
            }
        }
        if (!known) {
            void* const node = ::nfs::containers::NodeList::CreateValueNode(
                head, At<void*>(head, 0x4), &key);
            ::nfs::Named<GrowFn>(&::nfs::stl::ListIncsize)(list, 1u);
            At<void*>(head, 0x4) = node;
            At<void*>(At<void*>(node, 0x4), 0x0) = node;
        }
    }
    At<void*>(self, 0x100) = cop;
    Slot<PlainFn>(cop, 0x54)(cop);
    return cop;
}

}  // namespace nfs::audio
NFS_BIND_CODE(0x0071f860, nfs::audio::Recruit_71f860);
NFS_DIAGNOSTIC_CODE(0x0071f860, nfs::audio::Recruit_71f860);
