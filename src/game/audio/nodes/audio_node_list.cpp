#include "game/audio/nodes/audio_node_list.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) Node {
    Node* volatile next;
    Node* volatile previous;
};
struct __attribute__((may_alias)) Head { Node* volatile first; };
static_assert(sizeof(Node) == 8 && offsetof(Node, next) == 0 && offsetof(Node, previous) == 4);
static_assert(sizeof(Head) == 4 && offsetof(Head, first) == 0);
} // namespace

void* NFS_THISCALL AudioNodeList::PushFront(void* list, void* node) {
    auto* const head = static_cast<Head*>(list);
    auto* const item = static_cast<Node*>(node);
    Node* const first = head->first;
    item->previous = nullptr;
    item->next = first;
    // Aliasing with the node's own words can change the head during insertion.
    Node* const current = head->first;
    if (current != nullptr) current->previous = item;
    head->first = item;
    return item;
}

void NFS_THISCALL AudioNodeList::Unlink(void* list, void* node) {
    auto* const head = static_cast<Head*>(list);
    auto* const item = static_cast<Node*>(node);
    Node* const first = head->first;
    if (item == first) head->first = first->next;
    Node* const previous = item->previous;
    if (previous != nullptr) previous->next = item->next;
    // These reads occur after the preceding independent fixup, not up front.
    Node* const next = item->next;
    if (next != nullptr) next->previous = item->previous;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0081962e, nfs::audio::AudioNodeList::PushFront);
NFS_DIAGNOSTIC_CODE(0x0081962e, nfs::audio::AudioNodeList::PushFront);
NFS_BIND_CODE(0x00819648, nfs::audio::AudioNodeList::Unlink);
NFS_DIAGNOSTIC_CODE(0x00819648, nfs::audio::AudioNodeList::Unlink);
