#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/voices/voice_chain_dispatch.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/streams/decoded_sample_stream_handler.h"
#include "game/audio/streams/looping_decoded_sample_stream_handler.h"
#include "game/audio/streams/queued_decoded_sample_stream_handler.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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

}  // namespace

// 0x008259DB, 101 bytes. Fill two identical three-word parameter blocks
// (0x2C, 0x30, 0x3C at 0x009C23AC and again at 0x009C23B8) and two
// identical three-slot handler tables (0x009C234C and 0x009C2358) with the
// entries 0x00826C28, 0x00826927 and 0x00826B4F. The handlers are stored as
// the original stores them; the decoded-sample kind uses its typed owner.
// cdecl, no arguments, bare `ret`.
void InstallHandlers_8259db() {
    VoiceChainSizeSlot(11u) = 0x3cu;
    Global<unsigned>(NFS_ADDR(MixerWorkingSetState().handlerSpan)) = 0x3cu;
    VoiceChainSizeSlot(10u) = 0x30u;
    VoiceChainSizeSlot(13u) = 0x30u;
    VoiceChainSizeSlot(9u) = 0x2cu;
    VoiceChainSizeSlot(12u) = 0x2cu;
    VoiceChainBuilderSlot(9u) = reinterpret_cast<unsigned>(&DecodedSampleStreamHandler::Setup);
    VoiceChainBuilderSlot(11u) = reinterpret_cast<unsigned>(&QueuedDecodedSampleStreamHandler::Setup);
    VoiceChainBuilderSlot(10u) = reinterpret_cast<unsigned>(&LoopingDecodedSampleStreamHandler::Setup);
    VoiceChainBuilderSlot(12u) = reinterpret_cast<unsigned>(&DecodedSampleStreamHandler::Setup);
    VoiceChainBuilderSlot(14u) = reinterpret_cast<unsigned>(&QueuedDecodedSampleStreamHandler::Setup);
    VoiceChainBuilderSlot(13u) = reinterpret_cast<unsigned>(&LoopingDecodedSampleStreamHandler::Setup);
}

// 0x008245D4, 134 bytes. Link output `sourcePort` (1 or 2: the slot at
// +0x10 or +0x14) of `source` to input `targetPort` (1 or 2: +0x8 or +0xC)
// of `target`. The input must be free; the output is overwritten without
// a check. The target remembers the source port in its byte at +0x1A.
// Answers 0, or -1 for a bad port or an occupied input. cdecl, bare `ret`.
int LinkPorts_8245d4(unsigned char* source, unsigned char* target,
                     int sourcePort, int targetPort) {
    unsigned outputOffset;
    if (sourcePort == 1) {
        outputOffset = 0x10u;
    } else if (sourcePort == 2) {
        outputOffset = 0x14u;
    } else {
        return -1;
    }
    unsigned inputOffset;
    if (targetPort == 1) {
        inputOffset = 0x8u;
    } else if (targetPort == 2) {
        inputOffset = 0xcu;
    } else {
        return -1;
    }
    if (At<unsigned char*>(target, inputOffset) != nullptr) {
        return -1;
    }
    At<unsigned char*>(source, outputOffset) = target;
    At<unsigned char*>(target, inputOffset) = source;
    At<unsigned char>(target, 0x1a) = static_cast<unsigned char>(sourcePort);
    return 0;
}

// 0x0082E850, 132 bytes. Walk the 12-byte records after `record` up to
// and including `last`, marking them with bit 0x8000 of the word at +0x4.
// The kind is bits 26..28 of that word, taken from `record` itself. A
// record of another kind is marked only once `mode` has become 0. A record
// of the same kind stops the walk, marked, when its bits 8..14 are 1 and
// its bits 20..22 are 4; otherwise it stops unmarked when `flag` is 0, and
// else is marked and turns `mode` to 0. A negative `flag` does nothing.
// cdecl, bare `ret`; callers ignore eax.
void MarkFollowing_82e850(unsigned char* record, int flag,
                          unsigned char* last) {
    const unsigned kind = (At<unsigned>(record, 0x4) >> 26) & 7u;
    int mode = flag;
    for (unsigned char* cur = record + 0xc; cur <= last; cur += 0xc) {
        if (mode < 0) {
            return;
        }
        const unsigned word = At<unsigned>(cur, 0x4);
        if (((word >> 26) & 7u) == kind) {
            if ((word & 0x7f00u) == 0x100u &&
                (word & 0x700000u) == 0x400000u) {
                At<unsigned>(cur, 0x4) |= 0x8000u;
                return;
            }
            if (flag == 0) {
                return;
            }
            mode = 0;
            At<unsigned>(cur, 0x4) = word | 0x8000u;
        } else if (mode == 0) {
            At<unsigned>(cur, 0x4) = word | 0x8000u;
        }
    }
}

// 0x0082E8E0, 148 bytes. Search backwards from the 12-byte record before
// `record` down to the first record at `owner` + 0x14 for one of the same
// kind (bits 26..28 of the word at +0x4) whose bits 8..14 are 1. Answer 0
// when there is none or its bits 20..22 are not zero. Otherwise store its
// index in the owner's byte at +0x10, clear bit 0x8000 on every record from
// it up to and including `record`, and answer 1. cdecl, bare `ret`.
int UnmarkFromOpener_82e8e0(unsigned char* record, unsigned char* owner) {
    const unsigned kind = (At<unsigned>(record, 0x4) >> 26) & 7u;
    unsigned char* const first = owner + 0x14;
    unsigned char* cur = record - 0xc;
    for (;;) {
        if (cur < first) {
            return 0;
        }
        const unsigned word = At<unsigned>(cur, 0x4);
        if (((word >> 26) & 7u) == kind && (word & 0x7f00u) == 0x100u) {
            break;
        }
        cur -= 0xc;
    }
    if ((At<unsigned>(cur, 0x4) & 0x700000u) != 0) {
        return 0;
    }
    At<unsigned char>(owner, 0x10) =
        static_cast<unsigned char>(static_cast<int>(cur - first) / 12);
    for (; cur <= record; cur += 0xc) {
        At<unsigned>(cur, 0x4) &= 0xffff7fffu;
    }
    return 1;
}

// 0x0082FF00, 126 bytes. Map `value` through the pair list of entry
// `index` of the table the object at 0x009C2964 points to: the entry is
// table[+0x18] + 4 * word[table[+0x1C] + 2 * index]; the low 12 bits of its
// word at +0x4 pick a span of the offset array at table[+0x30], and each
// word of that span (relative to table[+0x18]) is a pair whose signed high
// half, when equal to the current value, replaces it with its low half.
// A negative index, or a pair count of zero, answers `value` unchanged.
// An index above the word at +0x12 reads through a null entry, as the
// original does (`xor eax,eax` then `mov eax,[eax+0x4]` at 0x0082FF2F).
// cdecl, bare `ret`.
int MapThroughPairs_82ff00(int index, int value) {
    if (index < 0) {
        return value;
    }
    unsigned char* const object = Global<unsigned char*>(::nfs::audio::ActiveBankAddress());
    unsigned char* const base = At<unsigned char*>(object, 0x18);
    unsigned char* entry;
    if (index > static_cast<int>(At<unsigned short>(base, 0x12))) {
        entry = ::nfs::Opaque(static_cast<unsigned char*>(nullptr));
    } else {
        const unsigned short* const order =
            At<unsigned short*>(object, 0x1c);
        entry = base + order[index] * 4u;
    }
    const unsigned code = At<unsigned>(entry, 0x4) & 0xfffu;
    if (code == 0) {
        return value;
    }
    const int* const spans = At<int*>(object, 0x30);
    const int start = spans[code - 1];
    const int* const pairs = reinterpret_cast<const int*>(base + start * 4);
    const int count = spans[code] - start;
    int result = value;
    for (int i = 0; i < count; ++i) {
        const int pair = pairs[i];
        if (result == (pair >> 16)) {
            result = pair & 0xffff;
        }
    }
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008259db, nfs::audio::InstallHandlers_8259db);
NFS_DIAGNOSTIC_CODE(0x008259db, nfs::audio::InstallHandlers_8259db);
NFS_BIND_CODE(0x008245d4, nfs::audio::LinkPorts_8245d4);
NFS_DIAGNOSTIC_CODE(0x008245d4, nfs::audio::LinkPorts_8245d4);
NFS_BIND_CODE(0x0082e850, nfs::audio::MarkFollowing_82e850);
NFS_DIAGNOSTIC_CODE(0x0082e850, nfs::audio::MarkFollowing_82e850);
NFS_BIND_CODE(0x0082e8e0, nfs::audio::UnmarkFromOpener_82e8e0);
NFS_DIAGNOSTIC_CODE(0x0082e8e0, nfs::audio::UnmarkFromOpener_82e8e0);
NFS_BIND_CODE(0x0082ff00, nfs::audio::MapThroughPairs_82ff00);
NFS_DIAGNOSTIC_CODE(0x0082ff00, nfs::audio::MapThroughPairs_82ff00);
