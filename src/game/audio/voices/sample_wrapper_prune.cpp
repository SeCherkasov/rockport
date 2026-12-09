#include "game/audio/voices/sample_wrapper_detail.h"
#include "game/memory/legacy/memory.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"
namespace nfs::stl { void NFS_THISCALL ListIncsize(void*, unsigned); void NFS_THISCALL ElementFree_4cc730(void*); }
namespace nfs::audio {
using namespace sampledetail;
namespace {
struct Selection {
    volatile unsigned* arguments;
    SampleRegistry* row;
    containers::NodeList list;
    unsigned taken;
    volatile bool active;
};
void ReleaseNode(void* node) {
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, node, 12, nullptr);
}
void Cleanup(void* payload) {
    auto& frame = *static_cast<Selection*>(payload);
    if (frame.active) stl::ElementFree_4cc730(&frame.list);
}
void SelectAndDestroy(void* payload) {
    auto& frame = *static_cast<Selection*>(payload);
    void* head = containers::NodeList::CreateSentinel(12);
    frame.list.head = static_cast<containers::RingLinks*>(head);
    frame.list.size = 0;
    unsigned walk = Word(frame.row, offsetof(SampleRegistry, samples));
    unsigned count = Word(frame.row, offsetof(SampleRegistry, count));
    unsigned end = walk + count * 4u;
    // Native EH credit is a separate local at entry ESP-4, not argument0.
    frame.active = true;
    while (walk != end) {
        unsigned sample = Word(reinterpret_cast<void*>(walk));
        if (Word(reinterpret_cast<void*>(sample)) != 0) {
            void* const descriptor = reinterpret_cast<void*>(Word(reinterpret_cast<void*>(sample), 4));
            const unsigned rank = At<unsigned char>(descriptor, 0xe);
            if (static_cast<int>(rank) <= Signed(frame.arguments[1])) {
                void* const previous = reinterpret_cast<void*>(Word(head, 4));
                void* const oldHead = head;
                void* node = containers::NodeList::CreateValueNode(head, previous, &sample);
                stl::ListIncsize(&frame.list, 1);
                At<void*>(oldHead, 4) = node;
                At<void*>(reinterpret_cast<void*>(Word(node, 4))) = node;
                ++frame.taken;
                head = frame.list.head;
            }
        }
        if (frame.arguments[2] == frame.taken) break;
        count = Word(frame.row, offsetof(SampleRegistry, count));
        const unsigned data = Word(frame.row, offsetof(SampleRegistry, samples));
        walk += 4;
        end = data + count * 4u;
    }
    unsigned cell = Word(head);
    while (cell != reinterpret_cast<unsigned>(head)) {
        auto* sample = reinterpret_cast<SampleWrapper*>(Word(reinterpret_cast<void*>(cell), 8));
        sample->Destroy();
        cell = Word(reinterpret_cast<void*>(cell));
    }
    cell = Word(head);
    At<void*>(head) = head;
    frame.active = false;
    At<void*>(head, 4) = head;
    while (cell != reinterpret_cast<unsigned>(head)) {
        const unsigned next = Word(reinterpret_cast<void*>(cell));
        ReleaseNode(reinterpret_cast<void*>(cell));
        cell = next;
    }
    ReleaseNode(head);
}
}
int SampleWrapper::Prune(volatile unsigned* arguments) {
    if (arguments[2] == 0) return 0;
    // Unlike Playback::Prune, this row is captured before the sentinel call.
    SampleRegistry* const row = FindSampleRegistry(arguments[0]);
    if (row == nullptr) return 0;
    Selection frame;
    frame.arguments = arguments;
    frame.row = row;
    frame.taken = 0;
    frame.active = false;
    platform::RunWithRuntimeCleanup(SelectAndDestroy, Cleanup, &frame);
    return Signed(frame.taken);
}
}
