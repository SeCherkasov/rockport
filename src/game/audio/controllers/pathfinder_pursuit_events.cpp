#include "game/message/names/shared_message_keys.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }

namespace nfs::audio {
namespace {
using PathfinderMessage = void* NFS_THISCALL(void*, int, int, int, int);
using FlowMessage = void* NFS_THISCALL(void*, int);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void StampAndDeliver(void* message, unsigned hash) {
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(message) + 4) = hash;
    ::nfs::frontend::Hermes_Message_Deliver(message);
}
}

// Native scratch is borrowed through synchronous constructors and deliveries.
// The CRC and the three path messages occupy distinct native cells.
struct PathfinderSoundController::PursuitEventFrame {
    unsigned savedEsi;
    volatile unsigned crc;
    unsigned char flow[0x14];
    unsigned char interactive[0x20];
    unsigned char event[0x20];
    unsigned char resume[0x20];
};

void PathfinderSoundController::DispatchPursuitIncoming(
        PursuitEventFrame* frame, unsigned kind, const volatile int* detail) {
    static_assert(sizeof(PursuitEventFrame) == 0x7c);
    static_assert(offsetof(PursuitEventFrame, crc) == 4);
    static_assert(offsetof(PursuitEventFrame, flow) == 8);
    static_assert(offsetof(PursuitEventFrame, interactive) == 0x1c);
    static_assert(offsetof(PursuitEventFrame, event) == 0x3c);
    static_assert(offsetof(PursuitEventFrame, resume) == 0x5c);

    switch (kind) {
    case 0: {
        unsigned value = pathfinder_voices::PursuitMusicSelector();
        asm volatile("" : "+r"(value) : : "memory");
        auto* voice = pathfinder_voices::Slot(0);
        const unsigned track = voice->trackKey;
        AudioGroupRegistry::SetNamedValue(track,
            reinterpret_cast<const char*>(NFS_AT(rdata_00896E94)), value);
        return;
    }
    case 2: {
        const char* const done = reinterpret_cast<const char*>(NFS_AT(rdata_00896E84));
        const unsigned pathHash = ::nfs::HashString(done);
        void* path = CodeAt<PathfinderMessage>(0x00405da0u)(frame->interactive, 0, 0, 0, 0);
        StampAndDeliver(path, pathHash);
        const unsigned flowHash = ::nfs::HashString(done);
        void* flow = CodeAt<FlowMessage>(0x004ae340u)(frame->flow, 0);
        StampAndDeliver(flow, flowHash);
        return;
    }
    case 3: {
        const int heldDetail = *detail;
        const char* const event = reinterpret_cast<const char*>(NFS_AT(eventMessageKey));
        if (heldDetail == 0) {
            const unsigned hash = ::nfs::HashString(event);
            void* path = CodeAt<PathfinderMessage>(0x00405da0u)(frame->event, 0, 0x13, 0, 0);
            StampAndDeliver(path, hash);
        } else if (heldDetail == 1) {
            // The constructor initializes this raw cell; no invented zero store.
            ::nfs::sweep06::UCrc32_UCrc32(const_cast<unsigned*>(&frame->crc), event);
            void* path = CodeAt<PathfinderMessage>(0x00405da0u)(frame->resume, 0, 0x14, 0, 0);
            const unsigned hash = frame->crc; // Late, after the message constructor.
            StampAndDeliver(path, hash);
        }
        return;
    }
    default:
        return;
    }
}

void PathfinderSoundController::DispatchPursuitEvent(unsigned kind, int detail) {
    PursuitEventFrame frame;
    volatile int detailHome = detail;
    DispatchPursuitIncoming(&frame, kind, &detailHome);
}

void PathfinderSoundController::PursuitEventEntry(void*, unsigned, int) {
    asm volatile(
        "mov 8(%%esp),%%eax\n\t"
        "sub $0x78,%%esp\n\t.cfi_adjust_cfa_offset 0x78\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-128\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-132\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "lea 0x8c(%%ebp),%%edx\n\tpush %%edx\n\tpush %%eax\n\t"
        "lea 4(%%ebp),%%edx\n\tpush %%edx\n\tcall %P[dispatch]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,128\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $0x78,%%esp\n\t.cfi_adjust_cfa_offset -0x78\n\tret\n\t"
        : : [dispatch] "i"(&PathfinderSoundController::DispatchPursuitIncoming));
}
}

NFS_BIND_CODE(0x004b6440, nfs::audio::PathfinderSoundController::PursuitEventEntry);
NFS_DIAGNOSTIC_CODE(0x004b6440, nfs::audio::PathfinderSoundController::PursuitEventEntry);
