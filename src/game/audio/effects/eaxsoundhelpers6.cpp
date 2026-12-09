#include "game/audio/voices/stitch_playback_banks.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/containers/partition_sort.h"
#include "game/audio/voices/sample_wrapper.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::memory {
void HeapFree(void* block);
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory



// Current, DestroyThree, Differs, Free and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C96E0, 51 bytes. for_each over a list of [first, last) whose nodes
// keep the next at +0x0: the function (cdecl) gets each node's +0x8 and
// +0xC; the function is answered. cdecl, bare `ret`.
using Visit4c96e0Fn = void(unsigned first, unsigned second);

Visit4c96e0Fn* Visit_4c96e0(void* node, void* last, Visit4c96e0Fn* visit) {
    for (; node != last; node = At<void*>(node, 0x0)) {
        visit(At<unsigned>(node, 0x8), At<unsigned>(node, 0xc));
    }
    return visit;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C9720, 47 bytes. for_each over a list of [first, last) whose nodes
// keep the next at +0x0: the function (cdecl) gets each node's +0x8; the
// function is answered. cdecl, bare `ret`.
using Visit4c9720Fn = void(unsigned value);

Visit4c9720Fn* Visit_4c9720(void* node, void* last, Visit4c9720Fn* visit) {
    for (; node != last; node = At<void*>(node, 0x0)) {
        visit(At<unsigned>(node, 0x8));
    }
    return visit;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using CdeclOneFn = void(void* argument);

}  // namespace

// 0x004CA600, 95 bytes. Frees entry `index` of the table at +0xE0: a set
// entry is first closed (0x00831109, cdecl), then the entry as re-read goes
// back to the heap (Heap_Free 0x004655F0, cdecl) when set and is cleared;
// the count at +0xEC drops by one and is clamped at zero. Thiscall,
// `ret 0x4`.
void NFS_THISCALL Free_4ca600(void* self, unsigned index) {
    if (At<void**>(self, 0xe0)[index] == nullptr) {
        return;
    }
    MessageBankRecordBinding::Detach(At<void**>(self, 0xe0)[index]);
    void* const block = At<void**>(self, 0xe0)[index];
    if (block != nullptr) {
        ::nfs::Named<CdeclOneFn>(&::nfs::memory::HeapFree)(block);
    }
    At<void**>(self, 0xe0)[index] = nullptr;
    const int left = At<int>(self, 0xec) - 1;
    At<int>(self, 0xec) = left;
    if (left < 0) {
        At<int>(self, 0xec) = 0;
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004CA770, 18 bytes. Word `+0xF8` of the table held at +0xE0.
// Thiscall, `ret`.
unsigned NFS_THISCALL Current_4ca770(void* self) {
    return static_cast<unsigned*>(At<void*>(self, 0xe0u))
        [At<unsigned>(self, 0xf8u)];
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004CB220, 74 bytes. Insert the pair (E+4, E+8) into the sorted vector
// of pairs (elements from +0x4, size at +0xC): the upper bound comes from
// 0x004C70A0 (cdecl, four words: first, last, &pair, 0), and 0x004C0EC0
// (thiscall, `ret 0xc`) inserts one copy of `**value` there -- the
// original parks the pair's address in its own first argument slot and
// passes that slot's address. thiscall, `ret 0x8`.
struct Pair_4cb220 {
    unsigned first;
    unsigned second;
};
static_assert(sizeof(Pair_4cb220) == 8);

using Insert4cb220BoundFn = void*(void* first, void* last, void* key,
                                  unsigned predicate);
using Insert4cb220FillFn = void NFS_THISCALL(
    void* self, void* where, unsigned count,
    const Pair_4cb220* const* value);

void NFS_THISCALL Insert_4cb220(void* self, unsigned first,
                                unsigned second) {
    Pair_4cb220 pair = {first, second};
    const Pair_4cb220* held = &pair;
    unsigned char* const begin = At<unsigned char*>(self, 0x4);
    const unsigned count = At<unsigned>(self, 0xc);
    void* const where = ::nfs::CodeAt<Insert4cb220BoundFn>(0x004c70a0u)(
        begin, begin + count * 8u, &pair, 0u);
    ::nfs::CodeAt<Insert4cb220FillFn>(0x004c0ec0u)(self, where, 1u, &held);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace

// 0x004CC5D0, 116 bytes. Unlinks a sample wrapper from a playback: the
// pair list of the bank selected by the signed byte +0x8 of the playback's
// +0x1C record (0x009123E0 + bank * 0x168: begin at +0x4, count at +0xC,
// pairs of 8 bytes) is searched for (wrapper, playback); a match is erased
// (0x004C0280, thiscall on the list, `ret 0x8`: first, first + 8). The
// wrapper is then destroyed (0x004CAB80, thiscall, tail jump) either way.
// Cdecl, bare `ret`.
using Unlink4cc5d0EraseFn = void NFS_THISCALL(void* list, void* first,
                                              void* last);

void UnlinkSample_4cc5d0(void* wrapper, void* playback) {
    const int bank = At<signed char>(At<void*>(playback, 0x1c), 0x8);
    auto* const list = playbackdetail::Bank(static_cast<unsigned>(bank));
    unsigned char* entry = At<unsigned char*>(list, 0x4);
    if (entry != At<unsigned char*>(list, 0x4) + At<int>(list, 0xc) * 8) {
        unsigned char* const end =
            At<unsigned char*>(list, 0x4) + At<int>(list, 0xc) * 8;
        do {
            if (At<void*>(entry, 0x0) == wrapper &&
                At<void*>(entry, 0x4) == playback) {
                ::nfs::CodeAt<Unlink4cc5d0EraseFn>(0x004c0280u)(
                    list, entry, entry + 8);
                break;
            }
            entry += 8;
        } while (entry != end);
    }
    DestroySample_4cab80(static_cast<SampleWrapper*>(wrapper));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004CE3D0, 63 bytes. Among the 8-byte entries in [+0x4, +0x8) the
// first whose leading word is the key gets that word replaced by the
// second argument; the range is then re-read and passed with its entry
// count to 0x004CD280 (cdecl: begin, end, count). The one caller
// (0x0071FD2D) never reads eax. Thiscall, `ret 0x8`.

void NFS_THISCALL Rekey_4ce3d0(void* self, unsigned key, unsigned value) {
    unsigned* const end = At<unsigned*>(self, 0x8);
    for (unsigned* entry = At<unsigned*>(self, 0x4); entry != end;
         entry += 2) {
        if (*entry == key) {
            *entry = value;
            break;
        }
    }
    unsigned char* const first = At<unsigned char*>(self, 0x4);
    unsigned char* const last = At<unsigned char*>(self, 0x8);
    nfs::containers::PartitionSort::SortAudioEffects(
        first, last, static_cast<int>(last - first) >> 3);
}

}  // namespace nfs::audio



namespace nfs::audio {
// 0x004D1E60, 22 bytes. One when the first words of this and of the
// argument differ. Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL Differs_4d1e60(void* self, void* other) {
    return At<int>(self, 0x0u) != At<int>(other, 0x0u) ? 1u : 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D1E80, 22 bytes. One when the first word of this is greater
// (signed) than that of the argument. Thiscall, one stack word,
// `ret 0x4`.
unsigned NFS_THISCALL Greater_4d1e80(void* self, void* other) {
    return At<int>(self, 0x0u) > At<int>(other, 0x0u) ? 1u : 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D2000, 20 bytes. al is one when every bit of the mask is set in
// the word at +0xEC; the upper bytes of eax stay the mask's. Thiscall,
// one stack word, `ret 0x4`.
unsigned NFS_THISCALL HasAll_4d2000(void* self, unsigned mask) {
    const unsigned all = (At<unsigned>(self, 0xecu) & mask) == mask ? 1u : 0u;
    return (mask & 0xffffff00u) | all;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D2970, 19 bytes. One when the argument equals the word at +0x1C.
// Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL Matches_4d2970(void* self, unsigned value) {
    return value == At<unsigned>(self, 0x1cu) ? 1u : 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using CallbackFn_4d2990 = unsigned(int channel);

}  // namespace

// 0x004D2990, 26 bytes. Calls the callback at +0x0C (cdecl) with the low
// four bits of byte +0x03 sign-extended; eax is zero without one. The
// stack word is never read. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Notify_4d2990(void* self, unsigned /*unused*/) {
    CallbackFn_4d2990* const callback = At<CallbackFn_4d2990*>(self, 0xcu);
    if (callback == nullptr) {
        return 0u;
    }
    return callback(At<signed char>(self, 0x3u) & 0xf);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D2A50, 26 bytes. Byte-for-byte twin of 0x004D2990. Thiscall,
// `ret 0x4`.
unsigned NFS_THISCALL Notify_4d2a50(void* self, unsigned /*unused*/) {
    CallbackFn_4d2990* const callback = At<CallbackFn_4d2990*>(self, 0xcu);
    if (callback == nullptr) {
        return 0u;
    }
    return callback(At<signed char>(self, 0x3u) & 0xf);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c96e0, nfs::audio::Visit_4c96e0);
NFS_DIAGNOSTIC_CODE(0x004c96e0, nfs::audio::Visit_4c96e0);
NFS_BIND_CODE(0x004c9720, nfs::audio::Visit_4c9720);
NFS_DIAGNOSTIC_CODE(0x004c9720, nfs::audio::Visit_4c9720);
NFS_BIND_CODE(0x004ca600, nfs::audio::Free_4ca600);
NFS_DIAGNOSTIC_CODE(0x004ca600, nfs::audio::Free_4ca600);
NFS_BIND_CODE(0x004ca770, nfs::audio::Current_4ca770);
NFS_DIAGNOSTIC_CODE(0x004ca770, nfs::audio::Current_4ca770);
NFS_BIND_CODE(0x004cb220, nfs::audio::Insert_4cb220);
NFS_DIAGNOSTIC_CODE(0x004cb220, nfs::audio::Insert_4cb220);
NFS_BIND_CODE(0x004cc5d0, nfs::audio::UnlinkSample_4cc5d0);
NFS_DIAGNOSTIC_CODE(0x004cc5d0, nfs::audio::UnlinkSample_4cc5d0);
NFS_BIND_CODE(0x004ce3d0, nfs::audio::Rekey_4ce3d0);
NFS_DIAGNOSTIC_CODE(0x004ce3d0, nfs::audio::Rekey_4ce3d0);
NFS_BIND_CODE(0x004d1e60, nfs::audio::Differs_4d1e60);
NFS_DIAGNOSTIC_CODE(0x004d1e60, nfs::audio::Differs_4d1e60);
NFS_BIND_CODE(0x004d1e80, nfs::audio::Greater_4d1e80);
NFS_DIAGNOSTIC_CODE(0x004d1e80, nfs::audio::Greater_4d1e80);
NFS_BIND_CODE(0x004d2000, nfs::audio::HasAll_4d2000);
NFS_DIAGNOSTIC_CODE(0x004d2000, nfs::audio::HasAll_4d2000);
NFS_BIND_CODE(0x004d2970, nfs::audio::Matches_4d2970);
NFS_DIAGNOSTIC_CODE(0x004d2970, nfs::audio::Matches_4d2970);
NFS_BIND_CODE(0x004d2990, nfs::audio::Notify_4d2990);
NFS_DIAGNOSTIC_CODE(0x004d2990, nfs::audio::Notify_4d2990);
NFS_BIND_CODE(0x004d2a50, nfs::audio::Notify_4d2a50);
NFS_DIAGNOSTIC_CODE(0x004d2a50, nfs::audio::Notify_4d2a50);
