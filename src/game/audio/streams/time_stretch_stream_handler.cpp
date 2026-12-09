#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/time_stretch_block_processor.h"
#include "game/audio/formats/packed_integer.h"
#include "game/audio/streams/time_stretch_stream_handler.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void Grow_8267dc(void**, int*, int, int);
void ZeroFill_822050(void*, int);
}
namespace nfs::video { int FindSlotByIdentifier_826838(int); }

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
void* Address(unsigned word) { return reinterpret_cast<void*>(word); }
using SourcePull = int(void*, int, void*, void*, int);
SourcePull* PullEntry(void* source) {
    return reinterpret_cast<SourcePull*>(*reinterpret_cast<volatile Word*>(source));
}
}

int TimeStretchStreamHandler::ConfigureIncoming(volatile unsigned* input) {
    auto* const state = reinterpret_cast<TimeStretchStreamState*>(input[0]);
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    const bool hasSlot = Signed(input[2]) >= 0;
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    if (hasSlot) {
        const int slot = Signed(input[2]);
        const int linked = VoiceDescriptionTable::LinkedOrSelf(slot);
        node.slot = video::FindSlotByIdentifier_826838(linked);
    } else {
        node.slot = -1;
    }
    const unsigned data = input[1];
    node.scale = 1.0f;
    node.cursor = reinterpret_cast<unsigned char*>(data + 6u);
    node.error = 0.0f;
    const unsigned block = *reinterpret_cast<volatile const unsigned char*>(data + 1u);
    node.blockSize = static_cast<int>(block << 1);
    const int available = ReadSignedBigEndian(
        reinterpret_cast<const unsigned char*>(data + 2u), 4);
    node.tailCount = 0;
    node.outputAvailable = 0;
    node.unk_3c = 0;
    node.scratch = nullptr;
    node.scratchCapacity = 0;
    node.inputAvailable = available;
    node.inlineBytes = 0x10bc;
    return 0;
}

int TimeStretchStreamHandler::PullIncoming(volatile unsigned* input) {
    auto* const state = reinterpret_cast<TimeStretchStreamState*>(input[0]);
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    const bool bypass = node.inputAvailable == 0;
    unsigned target = input[2];
    if (bypass) {
        const int mode = node.mode;
        void* const source = node.source;
        void* const output = Address(input[3]);
        return PullEntry(source)(source, 0xc8, output, Address(target), mode);
    }
    const int count = TimeStretchBlockProcessor::RequiredInput(state, Signed(input[1]));
    const int slot = node.slot;
    if (slot >= 0 && count > ::nfs::audio::StreamCallbackRegistry::Total(slot)) return 0;
    if (count > 0) {
        const unsigned bytes = static_cast<unsigned>(count) << 2;
        if (Signed(bytes) > node.inlineBytes) {
            const int need = Signed((static_cast<unsigned>(count) & ~0x3fu) + 0x40u);
            if (node.scratchCapacity < need) {
                Grow_8267dc(&state->scratch, &state->scratchCapacity, need, 4);
            }
            target = reinterpret_cast<unsigned>(node.scratch) + 8u;
        }
        const int mode = node.mode;
        void* const source = node.source;
        void* const output = Address(input[3]);
        const int got = PullEntry(source)(source, count, output, Address(target), mode);
        if (got <= 0) return got;
    }
    // The working input stays held across source callbacks. These two caller
    // words are read only when filling begins, then held through zero-fill.
    const unsigned output = input[3];
    const unsigned requested = input[1];
    const int written = TimeStretchBlockProcessor::Fill(state,
        Signed(requested), reinterpret_cast<float*>(target),
        reinterpret_cast<unsigned char*>(output));
    if (written < Signed(requested)) {
        const unsigned bytes = (requested - static_cast<unsigned>(written)) << 2;
        ZeroFill_822050(Address(output + (static_cast<unsigned>(written) << 2)),
                       Signed(bytes));
    }
    return Signed(requested);
}

void* TimeStretchStreamHandler::Release(TimeStretchStreamState* state) {
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    void* const scratch = node.scratch;
    if (scratch == nullptr) return nullptr;
    void* const answer = AudioRecordArena::ReleaseBlock(scratch);
    node.scratch = nullptr;
    node.scratchCapacity = 0;
    return answer;
}

#define STRETCH_FRONT(name, parameters, implementation) \
__attribute__((naked)) int TimeStretchStreamHandler::name parameters { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        :: "i"(&implementation) : "memory"); \
}
STRETCH_FRONT(Configure, (TimeStretchStreamState*, const unsigned char*, int), ConfigureIncoming)
STRETCH_FRONT(Pull, (TimeStretchStreamState*, int, void*, void*), PullIncoming)
#undef STRETCH_FRONT
} // namespace nfs::audio
NFS_BIND_CODE(0x008258d1, nfs::audio::TimeStretchStreamHandler::Configure);
NFS_DIAGNOSTIC_CODE(0x008258d1, nfs::audio::TimeStretchStreamHandler::Configure);
NFS_BIND_CODE(0x008257d1, nfs::audio::TimeStretchStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x008257d1, nfs::audio::TimeStretchStreamHandler::Pull);
NFS_BIND_CODE(0x008258ab, nfs::audio::TimeStretchStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x008258ab, nfs::audio::TimeStretchStreamHandler::Release);
