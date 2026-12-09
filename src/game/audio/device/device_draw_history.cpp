#include "game/audio/device/device_draw_history.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

volatile DeviceDrawHistory::Entry& DeviceDrawHistory::AtByteOffset(unsigned offset) {
    return *reinterpret_cast<volatile Entry*>(NFS_AT(bss_009C3128) + offset);
}

volatile unsigned& DeviceDrawHistory::Head() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C31A8));
}

int DeviceDrawHistory::Find(unsigned value, int depth, unsigned tag) {
    if (depth > 32) {
        depth = 32;
    }
    unsigned cursor = Head();
    int matched = 0;
    for (unsigned steps = 0; steps <= 32; ++steps) {
        if (matched >= depth) {
            return -1;
        }
        volatile Entry& entry = AtByteOffset(cursor * 4u);
        if (entry.tag == static_cast<unsigned short>(tag)) {
            const unsigned short storedValue = entry.value;
            ++matched;
            if (storedValue == static_cast<unsigned short>(value)) {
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

void DeviceDrawHistory::RememberIncoming(
    unsigned value, const volatile StackTagWord* tag) {
    // Native publishes the increment, then separately rereads for comparison/indexing.
    Head() = Head() + 1u;
    if (static_cast<int>(Head()) >= 32) {
        Head() = Head() & 0u;
    }
    const unsigned slot = Head();
    volatile Entry& entry = AtByteOffset(slot * 4u);
    entry.value = static_cast<unsigned short>(value);
    entry.tag = *tag;
}

void DeviceDrawHistory::Remember(unsigned value, unsigned tag) {
    const StackTagWord heldTag = static_cast<unsigned short>(tag);
    RememberIncoming(value, &heldTag);
}

void NFS_REGPARM3 DeviceDrawHistory::RememberEntry(
    int, int, unsigned value, unsigned tag) {
    // Only the address is passed: the original stack WORD is read after value publication.
    RememberIncoming(value, reinterpret_cast<const volatile StackTagWord*>(&tag));
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0083466d, nfs::audio::DeviceDrawHistory::Find);
NFS_DIAGNOSTIC_CODE(0x0083466d, nfs::audio::DeviceDrawHistory::Find);
NFS_BIND_CODE(0x008346cd, nfs::audio::DeviceDrawHistory::RememberEntry);
NFS_DIAGNOSTIC_CODE(0x008346cd, nfs::audio::DeviceDrawHistory::RememberEntry);
