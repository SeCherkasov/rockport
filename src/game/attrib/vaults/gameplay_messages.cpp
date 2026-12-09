#include "game/sim/interface_index_storage.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/original.h"
#include "game/frontend/messages/sms_inbox.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"


namespace nfs::attrib {
namespace {
using containers::RingLinks;
using containers::RingValueNode;

struct __attribute__((may_alias)) PlayerRegistry {
    unsigned char unk_00[0x34];
    void** players;
    unsigned unk_38;
    unsigned count;
};
static_assert(offsetof(PlayerRegistry, players) == 0x34);
static_assert(offsetof(PlayerRegistry, count) == 0x3c);

template<class Function>
Function* VirtualMethod(void* object, unsigned slot) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[slot];
}

// The registry's first player is consulted only after the inbox is flushed.
void NotifyPlayer() {
    auto& registry = *reinterpret_cast<PlayerRegistry*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    if (registry.count == 0) {
        return;
    }
    void* const player = *registry.players;
    if (player == nullptr) {
        return;
    }
    using Object = void* NFS_THISCALL(void*);
    void* const object = VirtualMethod<Object>(player, 8)(player);
    if (object == nullptr) {
        return;
    }
    void* const interfaces = static_cast<void**>(object)[1];
    void* const receiver = stl::SortedFindValue8(
        interfaces, CodeAddress(0x005659c0u));
    if (receiver != nullptr) {
        using Notify = void NFS_THISCALL(void*);
        VirtualMethod<Notify>(receiver, 7)(receiver);
    }
}
}  // namespace

void GameplayManager::QueueMessage(GameplayManager* manager, int id) {
    if ((id > 9 && id < 15) || id == 0x5f || id == 0x60) {
        frontend::SmsInbox::DeliverDirect(id);
        return;
    }
    const auto* const record = frontend::SmsInbox::Current().Find(
        static_cast<unsigned>(id));
    if (record != nullptr && record->status != 0) {
        return;
    }
    auto& pending = manager->PendingList();
    RingLinks* const head = pending.head;
    for (auto* node = static_cast<RingValueNode*>(head->next);
         reinterpret_cast<RingLinks*>(node) != head;
         node = static_cast<RingValueNode*>(node->links.next)) {
        if (node->value == static_cast<unsigned>(id)) {
            return;
        }
    }
    auto* const node = reinterpret_cast<RingLinks*>(
        containers::NodeList::CreateValueNode(head, head->previous, &id));
    pending.AddSize(1);
    head->previous = node;
    static_cast<RingLinks*>(node->previous)->next = node;
}

int GameplayManager::PushMessagesToInbox() {
    int first = -1;
    auto& pending = PendingList();
    for (auto* node = static_cast<RingValueNode*>(pending.head->next);
         reinterpret_cast<RingLinks*>(node) != pending.head;
         node = static_cast<RingValueNode*>(node->links.next)) {
        const int id = static_cast<int>(node->value);
        auto* const record = frontend::SmsInbox::Current().Find(node->value);
        if (record == nullptr) {
            continue;
        }
        if (record->ShouldDisplay() != 0 && first == -1) {
            first = id;
        }
        record->status = 2;
        record->sequence = frontend::SmsInbox::Current().NextSequence();
    }
    if (first == -1 && pending.size != 0) {
        first = static_cast<int>(static_cast<RingValueNode*>(pending.head->next)->value);
    }
    pending.ClearDetached(sizeof(RingValueNode));
    return first;
}

void GameplayManager::DeliverMessages() {
    if (PendingList().size == 0 || CanPlaySMS() == 0) {
        return;
    }
    const int id = PushMessagesToInbox();
    if (id != -1) {
        frontend::SmsInbox::Show(id);
    }
    NotifyPlayer();
}

}  // namespace nfs::attrib
