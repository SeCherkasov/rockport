#include "game/message/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/lua/values/object_associations.h"
#include "game/lua/memory/closure.h"
#include "game/lua/bindings/message_delivery_context.h"
#include "game/lua/bindings/script_record_events.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/state/value_stack.h"
#include "game/race/activities/gameplay_activity.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/message/events/arena.h"
#include "game/race/handlers/gameplay_handler.h"
#include "platform/runtime_cleanup.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
void NFS_THISCALL Erase_5f2530(void* tree, void* root);

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}

struct __attribute__((may_alias)) MessageView {
    void* vtable;
    unsigned char unk_04[0x14];
    unsigned kind;
    unsigned char unk_1c[0x10];
    GameplayActivity* activity;
    GameplayHandler* handler;
};
static_assert(offsetof(MessageView, kind) == 0x18);
static_assert(offsetof(MessageView, activity) == 0x2c);
static_assert(offsetof(MessageView, handler) == 0x30);

struct StartEventConstruction {
    GameplayActivity* activity;
    GameplayActivity* child;
    void* volatile storage;
    volatile bool armed;
};

void AccountFailedStartEvent(void* payload) {
    auto& operation = *static_cast<StartEventConstruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        // Native funclet875e50 accounts this arena record, never frees it.
        message::EventArena::Account(operation.storage);
    }
}

void ConstructStartEvent(void* payload) {
    auto& operation = *static_cast<StartEventConstruction*>(payload);
    operation.storage = message::EventArena::Allocate(0x10);
    operation.armed = true;
    if (operation.storage != nullptr) {
        const unsigned childKey = operation.child->object.attributes.Key();
        const unsigned ownerKey = operation.activity->object.attributes.Key();
        ::nfs::message::EventRecordStorage::InitializeTwo(
            operation.storage,
            NFS_AT_INT(rdata_008A6930, __builtin_offsetof(::nfs::copy::Rdata_008A6930, field_10)),
            reinterpret_cast<void*>(ownerKey),
            reinterpret_cast<void*>(childKey));
    }
    operation.armed = false;
}
}

void GameplayActivity::ClearHandlerGroups() {
    Erase_5f2530(&handlerGroups, handlerGroups.head->parent);
    using HandlerNode = stl::TreeNode<stl::Node24Vector::Value>;
    // Link stores may alias the header; retain each original head reload.
    auto& header = static_cast<volatile HandlerTree&>(handlerGroups);
    auto* head = header.head;
    static_cast<volatile HandlerNode*>(head)->parent = head;
    head = header.head;
    header.size = 0;
    static_cast<volatile HandlerNode*>(head)->left = head;
    head = header.head;
    static_cast<volatile HandlerNode*>(head)->right = head;
}

void GameplayActivity::Suspend() {
    if (running == 0) {
        return;
    }
    running = 0;
    object.MarkStreamUse(0);
    Flush();
    ClearHandlerGroups();
}

void GameplayActivity::Start() {
    if (running != 0) {
        return;
    }
    if (handlerGroups.size == 0) {
        BuildRecordTree();
    }
    running = 1;
    object.MarkStreamUse(1);
    const unsigned key = dispatchKey;
    if (key != 0) {
        Attach(key);
        return;
    }
    auto* const child = static_cast<GameplayActivity*>(FindRecordByName(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A3AF8))));
    StartEventConstruction operation{this, child, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructStartEvent, AccountFailedStartEvent, &operation);
}

void GameplayActivity::Shutdown() {
    Suspend();
    const char* const name = *reinterpret_cast<const char* const*>(object.attributes.base);
    void* const state = lua::LuaRuntime::Current()->Interpreter();
    static_cast<lua::ValueStack*>(state)->PushString(name);
    static_cast<lua::ValueStack*>(state)->PushNil();
    static_cast<lua::ValueStack*>(state)->SetTable(-10000);
    luaRegistered = 0;
    auto* const manager = attrib::GameplayManager::Current();
    const unsigned key = object.attributes.Key();
    manager->ForgetStateBlock(key);
    dispatchKey = 0;
}

int GameplayActivity::BuildActivityTables(void* state) {
    const int top = lua::ValueStack::Count(static_cast<const lua::ValueStack*>(state));
    auto** const box = static_cast<GameplayActivity**>(lua::UserDataBindings::AllocateAndPush(static_cast<lua::ValueStack*>(state), 4));
    *box = this;
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
    EnsureRegistryTable(state);
    static_cast<lua::ValueStack*>(state)->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A3B00)));
    static_cast<lua::ValueStack*>(state)->PushPointer(this);
    lua::NativeClosure::Push(static_cast<lua::ValueStack*>(state), reinterpret_cast<void*>(&lua::ScriptRecordEvents::Queue), 1);
    static_cast<lua::ValueStack*>(state)->SetTable(-10001);
    return top;
}

void GameplayActivity::HandleMessage(void* message) {
    void* const state = VirtualMethod<void* NFS_THISCALL(void*)>(message, 4)(message);
    int top = 0;
    bool built = false;
    stl::TreeNode<stl::Node24Vector::Value>* node;
    handlerGroups.Find<stl::Node24Vector>(&node, &dispatchKey);
    auto& value = static_cast<volatile stl::Node24Vector::Value&>(node->value);
    unsigned* cursor = value.first;
    if (cursor == value.last) {
        return;
    }
    auto* const envelope = static_cast<volatile MessageView*>(message);
    do {
        auto* const handler = reinterpret_cast<GameplayHandler*>(*cursor);
        if (handler->MessageKind() == envelope->kind) {
            envelope->activity = this;
            envelope->handler = handler;
            if (handler->MessagePassesFilters(message)) {
                static_cast<lua::MessageDeliveryContext*>(message)->EnsureTable();
                if (!built) {
                    top = BuildActivityTables(state);
                    built = true;
                }
                handler->HandleMessage(message);
            }
        }
        ++cursor;
    } while (cursor != value.last);
    if (built) {
        static_cast<lua::ValueStack*>(state)->SetTop(top);
    }
}

}  // namespace nfs::race
