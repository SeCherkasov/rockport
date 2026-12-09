#include "game/audio/voices/stitch_playback_detail.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio { void UnlinkSample_4cc5d0(void*, void*); }
namespace nfs::stl { void NFS_THISCALL ListIncsize(void*, unsigned); void NFS_THISCALL ElementFree_4cc670(void*); }
namespace nfs::audio {
using namespace playbackdetail;
namespace {
struct SelectedPair { unsigned wrapper; unsigned playback; };
struct PruneFrame {
    const volatile unsigned* arguments;
    containers::NodeList selected;
    unsigned taken;
    volatile bool ownsList;
};
void ReleaseNode(void* node) {
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, node, 16, nullptr);
}
void CleanupSelection(void* payload) {
    auto& frame = *static_cast<PruneFrame*>(payload);
    if (frame.ownsList) stl::ElementFree_4cc670(&frame.selected);
}

// The next link is read while both UnlinkSample arguments are still pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned DropAndNext(void* cell) {
    unsigned next;
    asm volatile("mov 12(%%esi),%%eax\n\tmov 8(%%esi),%%ecx\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P[drop]\n\tmov (%%esi),%%eax\n\tadd $8,%%esp"
      : "=a"(next), "+S"(cell)
      : [drop] "i"(&UnlinkSample_4cc5d0)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return next;
}

void PruneBody(void* payload) {
    auto& frame = *static_cast<PruneFrame*>(payload);
    void* head = containers::NodeList::CreateSentinel(16);
    frame.selected.head = static_cast<containers::RingLinks*>(head);
    frame.selected.size = 0;
    // Native captures the row only after the sentinel factory callback.
    PlaybackBank* bank = Bank(frame.arguments[0]);
    unsigned count = Word(bank, 12);
    unsigned endBase = Word(bank, 4);
    unsigned walk = Word(bank, 4);
    unsigned end = endBase + count * 8u;
    frame.ownsList = true;  //4CEBF0, after the initial table reads.
    while (walk != end) {
        SelectedPair pair;
        pair.wrapper = Word(reinterpret_cast<void*>(walk));
        pair.playback = Word(reinterpret_cast<void*>(walk), 4);
        void* descriptor = reinterpret_cast<void*>(Word(reinterpret_cast<void*>(pair.wrapper), 4));
        const unsigned rank = At<unsigned char>(descriptor, 0xe);
        const int wantedRank = static_cast<int>(frame.arguments[1]);
        if (static_cast<int>(rank) <= wantedRank) {
            void* previous = reinterpret_cast<void*>(Word(head, 4));
            void* const oldHead = head;
            void* const node = containers::NodeList::CreateWordNode(2, head, previous, &pair);
            stl::ListIncsize(&frame.selected, 1);
            // The old head's +4 address survives both callbacks.
            At<void*>(oldHead, 4) = node;
            At<void*>(reinterpret_cast<void*>(Word(node, 4))) = node;
            ++frame.taken;
            head = frame.selected.head;
        }
        if (frame.arguments[2] == frame.taken) break;
        count = Word(bank, 12);
        endBase = Word(bank, 4);
        walk += 8;
        end = endBase + count * 8u;
    }

    unsigned cell = Word(head);
    while (cell != reinterpret_cast<unsigned>(head)) cell = DropAndNext(reinterpret_cast<void*>(cell));

    // Native resets the first link before dropping credit0, then resets +4.
    cell = Word(head);
    At<void*>(head) = head;
    frame.ownsList = false;
    At<void*>(head, 4) = head;
    while (cell != reinterpret_cast<unsigned>(head)) {
        const unsigned next = Word(reinterpret_cast<void*>(cell));
        ReleaseNode(reinterpret_cast<void*>(cell));
        cell = next;
    }
    ReleaseNode(head);
}
}

int StitchPlayback::Prune(const volatile unsigned* arguments) {
    if (arguments[2] == 0) return 0;
    PruneFrame frame;  //Native leaves selected.unknown_00 untouched.
    frame.arguments = arguments;
    frame.taken = 0;
    frame.ownsList = false;
    platform::RunWithRuntimeCleanup(PruneBody, CleanupSelection, &frame);
    return static_cast<int>(frame.taken);
}
}
