#include "game/audio/device/device_draw_history.h"
#include "core/hook.h"

namespace nfs::audio {
unsigned Advance_83458f();

unsigned DeviceDrawHistory::DrawCandidate(int range) {
    const unsigned random = Advance_83458f();
    return ((random >> 16) * static_cast<unsigned>(range)) >> 16;
}

int DeviceDrawHistory::FindDrawDepth(
    unsigned candidate, int tag, int depth, unsigned head) {
    int matched = 0;
    unsigned cursor = head;
    for (unsigned steps = 0; steps <= 32; ++steps) {
        if (matched >= depth) {
            return -1;
        }
        volatile Entry& entry = AtByteOffset(cursor * 4u);
        if (entry.tag == static_cast<unsigned short>(tag)) {
            const unsigned short value = entry.value;
            ++matched;
            if (value == static_cast<unsigned short>(candidate)) {
                return matched - 1;
            }
        }
        --cursor;
        if (static_cast<int>(cursor) < 0) {
            cursor += 32u;
        }
    }
    return -1;
}

void DeviceDrawHistory::PublishDraw(unsigned head, unsigned selected, int tag) {
    unsigned next = head + 1u;
    Head() = next;
    if (static_cast<int>(next) >= 32) {
        next = 0;
        Head() = next;
    }
    volatile Entry& entry = AtByteOffset(next * 4u);
    entry.value = static_cast<unsigned short>(selected);
    entry.tag = static_cast<unsigned short>(tag);
}

short DeviceDrawHistory::DrawUnrepeated(int range, int tag) {
    int depth = range / 2;
    if (depth > 10) {
        depth = 10;
    }
    unsigned candidate = DrawCandidate(range);
    if (tag == -1) {
        return static_cast<short>(candidate);
    }

    const unsigned head = Head();
    unsigned selected = candidate;
    int deepest = -1;
    for (unsigned draws = 0; draws < 32; ++draws) {
        const int match = FindDrawDepth(candidate, tag, depth, head);
        if (match == -1) {
            selected = candidate;
            break;
        }
        if (match > deepest) {
            deepest = match;
            selected = candidate;
        }
        if (draws + 1u == 32u) {
            break;
        }
        candidate = DrawCandidate(range);
    }
    // Exhaustion records the deepest match but still replies with the last draw.
    PublishDraw(head, selected, tag);
    return static_cast<short>(candidate);
}

} // namespace nfs::audio

NFS_BIND_CODE(0x008346ff, nfs::audio::DeviceDrawHistory::DrawUnrepeated);
NFS_DIAGNOSTIC_CODE(0x008346ff, nfs::audio::DeviceDrawHistory::DrawUnrepeated);
