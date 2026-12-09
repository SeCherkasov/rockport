#include "game/lua/bindings/registry_lifecycle.h"
#include "game/containers/word_range.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/state/value_stack.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/race/activities/activity_record_cursor.h"

#include "core/original.h"
#include "game/containers/word_vector.h"
#include "game/memory/pools/fast_memory.h"
#include "game/message/events/event_object.h"
#include "game/race/handlers/gameplay_handler.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned width);
bool NFS_THISCALL ParentChainHasKey_5e2d70(void* activity, void* record);
int NFS_THISCALL CountMatching_5f5b90(void* activity, void* record, void* into);
}
namespace nfs::init {
void NFS_THISCALL AddOnce_61fd00(void* dispatcher, unsigned key, unsigned value);
}
namespace nfs::message {
void NFS_THISCALL RemoveFromList_61fd40(void* dispatcher, unsigned key, unsigned value);
unsigned* MStateEnter__GetKind(unsigned* out);
unsigned* MStateExit__GetKind(unsigned* out);
}
namespace nfs::lua {
void* PushNewTable_60e2e0(void* state);
}
namespace nfs::race {
void GameplayActivity::PostMessage(unsigned kind) {
    struct Posting {
        GameplayActivity* activity;
        message::EventObject event;
        unsigned kind;
        volatile bool armed;
    } posting;
    posting.activity = this;
    posting.kind = kind;
    posting.armed = false;
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Posting*>(payload);
            message::EventObject::Construct(&operation.event, operation.kind, 0, 0);
            void* const state = lua::LuaRuntime::Current()->Interpreter();
            // 5fa234 arms only after the runtime pointer has been fetched.
            operation.armed = true;
            operation.event.luaState = state;
            operation.activity->HandleMessage(&operation.event);
        },
        [](void* payload) {
            auto& operation = *static_cast<Posting*>(payload);
            if (operation.armed) {
                // 5fa249 disarms before the event's own destructor scope.
                operation.armed = false;
                operation.event.Release();
            }
        }, &posting);
}

void GameplayActivity::ChangeRecord(GameplayObject* record) {
    if (luaRegistered == 0) {
        Activate();
    }
    const unsigned key = reinterpret_cast<unsigned>(record);
    const unsigned previous = dispatchKey;
    if (key == previous) {
        return;
    }
    if (previous != 0) {
        unsigned kind;
        message::MStateExit__GetKind(&kind);
        PostMessage(kind);
    }
    Flush();
    if (luaRegistered == 0) {
        Activate();
    }
    dispatchKey = key;
    if (record != nullptr) {
        Attach(key);
        unsigned kind;
        message::MStateEnter__GetKind(&kind);
        PostMessage(kind);
    }
}

void* NFS_THISCALL Subscript_5f8f30(void* tree, const unsigned* key);

namespace {
using HandlerNode = stl::TreeNode<stl::Node24Vector::Value>;

struct HandlerCopyPolicy {
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* destination) {
        return ::nfs::containers::CopyWords(first, last, destination);
    }
};
static_assert(offsetof(HandlerNode, value) == 0xc);
static_assert(offsetof(stl::KeyAndVector, allocator) == 4);
static_assert(offsetof(stl::KeyAndVector, first) == 8);
static_assert(offsetof(stl::KeyAndVector, last) == 0xc);

void* CurrentDispatcher() {
    return lua::SubscriptionRegistryStorage();
}
ActivityRecordView* CurrentRecordHead() {
    return reinterpret_cast<ActivityRecordView*>(GameplayObjectRegistry::ActivityRecordHead());
}
void ReleaseBucket(stl::Vector* bucket) {
    unsigned* const first = bucket->first;
    if (first != nullptr) {
        // Native SUB/SAR2/SHL2, including wrap and discarded low address bits.
        const unsigned bytes = (reinterpret_cast<unsigned>(bucket->end) -
                                reinterpret_cast<unsigned>(first)) & ~3u;
        memory::FastMem::Global().Free(first, bytes, nullptr);
    }
    auto& storage = static_cast<volatile stl::Vector&>(*bucket);
    storage.first = nullptr;
    storage.last = nullptr;
    storage.end = nullptr;
}
}

void GameplayActivity::Flush() {
    if (activeHandlerKey == 0) {
        return;
    }
    HandlerNode* node;
    handlerGroups.Find<stl::Node24Vector>(&node, &activeHandlerKey);
    unsigned* cursor = node->value.first;
    auto& value = static_cast<volatile stl::Node24Vector::Value&>(node->value);
    if (cursor != value.last) {
        do {
            auto* const handler = reinterpret_cast<GameplayHandler*>(*cursor);
            const unsigned kind = handler->MessageKind();
            message::RemoveFromList_61fd40(CurrentDispatcher(), kind,
                                          reinterpret_cast<unsigned>(this));
            unsigned* const last = value.last;
            ++cursor;
            if (cursor == last) {
                break;
            }
        } while (true);
    }
    activeHandlerKey = 0;
}

void GameplayActivity::Attach(unsigned key) {
    const unsigned current = activeHandlerKey;
    if (current == key) {
        return;
    }
    if (current != 0) {
        Flush();
    }
    HandlerNode* node;
    handlerGroups.Find<stl::Node24Vector>(&node, &key);
    unsigned* cursor = node->value.first;
    auto& value = static_cast<volatile stl::Node24Vector::Value&>(node->value);
    if (cursor != value.last) {
        do {
            auto* const handler = reinterpret_cast<GameplayHandler*>(*cursor);
            const unsigned kind = handler->MessageKind();
            init::AddOnce_61fd00(CurrentDispatcher(), kind,
                               reinterpret_cast<unsigned>(this));
            unsigned* const last = value.last;
            ++cursor;
            if (cursor == last) {
                break;
            }
        } while (true);
    }
    activeHandlerKey = key;
}

void GameplayActivity::BuildRecordTree() {
    ClearHandlerGroups();
    ActivityRecordView* node = CurrentRecordHead();
    unsigned mask = 0xffffffffu;
    ActivityRecordCursor cursor{node, mask};
    if (node != nullptr) {
        if (node->selector == 0) {
            (void)cursor.Advance();
            node = cursor.node;
            mask = cursor.mask;
        }
        while (node != nullptr) {
            const unsigned key = reinterpret_cast<unsigned>(node);
            if (attrib::ParentChainHasKey_5e2d70(this, node)) {
                auto* const bucket = static_cast<stl::Vector*>(
                    Subscript_5f8f30(&handlerGroups, &key));
                ReleaseBucket(bucket);
                mask = cursor.mask;
            }
            // Native loads the next link before reloading the global head.
            node = static_cast<volatile ActivityRecordView*>(node)->next;
            ActivityRecordView* const head = CurrentRecordHead();
            while (node != head) {
                if ((mask & node->selector) != 0) {
                    break;
                }
                node = node->next;
            }
            if (node == head) {
                break;
            }
        }
    }
    auto& tree = static_cast<volatile HandlerTree&>(handlerGroups);
    HandlerNode* const head = tree.head;
    HandlerNode* entry = head->left;
    if (entry != head) {
        do {
            void* const key = reinterpret_cast<void*>(entry->value.key);
            auto* const bucket = reinterpret_cast<stl::Vector*>(&entry->value.allocator);
            const unsigned count = static_cast<unsigned>(
                attrib::CountMatching_5f5b90(this, key, nullptr));
            bucket->Reserve<HandlerCopyPolicy>(count);
            (void)attrib::CountMatching_5f5b90(this, key, bucket);
            HandlerTree::Next<stl::Node24Vector>(&entry);
        } while (entry != tree.head);
    }
}

void* GameplayActivity::FindRecordByName(const char* wanted) {
    auto& tree = static_cast<volatile HandlerTree&>(handlerGroups);
    HandlerNode* const head = tree.head;
    HandlerNode* node = head->left;
    if (node == head) {
        return nullptr;
    }
    do {
        auto* const record = reinterpret_cast<ActivityRecordView*>(node->value.key);
        void* slot = record->attributes.ValuePointer(0x3e225ec1u, 0);
        if (slot == nullptr) {
            slot = attrib::DefaultValuePtr(4);
        }
        const char* const name = *static_cast<const char* const*>(slot);
        if (str::Compare(name, wanted) == 0) {
            return record;
        }
        HandlerTree::Next<stl::Node24Vector>(&node);
    } while (node != tree.head);
    return nullptr;
}

void GameplayActivity::EnsureRegistryTable(void* state) {
    if (luaRegistered == 0) {
        Activate();
    }
    const char* const name = *reinterpret_cast<const char* const*>(object.attributes.base);
    static_cast<::nfs::lua::ValueStack*>(state)->PushString(name);
    static_cast<::nfs::lua::ValueStack*>(state)->GetTable(-10000);
    if (static_cast<::nfs::lua::ValueStack*>(state)->Kind(-1) == 0) {
        (void)static_cast<::nfs::lua::ValueStack*>(state)->SetTop(-2);
        (void)lua::PushNewTable_60e2e0(state);
        static_cast<::nfs::lua::ValueStack*>(state)->PushString(name);
        static_cast<::nfs::lua::ValueStack*>(state)->Push(-2);
        static_cast<::nfs::lua::ValueStack*>(state)->SetTable(-10000);
    }
    luaRegistered = 1;
}

}  // namespace nfs::race
