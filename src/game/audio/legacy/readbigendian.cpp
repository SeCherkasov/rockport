#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15



namespace nfs::audio {

// =========================================================== unknown ====

using nfs::b15::At;

// 0x00824500. Insert a node into a list kept sorted by the UNSIGNED word at
// +0x18, links at +0x8 forward and +0x10 back. When the node becomes the
// head the original does not touch the node's own back link, and that is
// kept: the caller has already cleared it.
void Insert_824500(void** head, void* node) {
    const unsigned short key = At<unsigned short>(node, 0x18);
    void* previous = nullptr;
    void* current = *head;
    while (current != nullptr) {
        if (At<unsigned short>(current, 0x18) >= key) {
            break;
        }
        previous = current;
        current = At<void*>(current, 0x8);
    }
    At<void*>(node, 0x8) = current;
    if (current != nullptr) {
        At<void*>(current, 0x10) = node;
    }
    if (previous == nullptr) {
        *head = node;
        return;
    }
    At<void*>(previous, 0x8) = node;
    At<void*>(node, 0x10) = previous;
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x00824500, nfs::audio::Insert_824500);
NFS_DIAGNOSTIC_CODE(0x00824500, nfs::audio::Insert_824500);
