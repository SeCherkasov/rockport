#include "game/lua/tables/packed_table_reader.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/state/value_stack.h"
#include "game/race/activities/gameplay_activity.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::attrib { void* DefaultValuePtr(unsigned width); }
namespace nfs::race {

namespace {
struct __attribute__((may_alias)) SavedActivityBlock {
    unsigned recordNameHash;
    unsigned payloadEncoding;
};
static_assert(sizeof(SavedActivityBlock) == 8);

void* RecordNameValue(GameplayObject* record) {
    void* value = record->attributes.ValuePointer(0x3e225ec1u, 0);
    if (value == nullptr) {
        value = attrib::DefaultValuePtr(4);
    }
    return value;
}
}

void GameplayActivity::Activate() {
    // The manager is captured before Key(), even if that callback replaces it.
    attrib::GameplayManager* const manager = attrib::GameplayManager::Current();
    const unsigned key = object.attributes.Key();
    auto* const block = static_cast<SavedActivityBlock*>(manager->FindStateBlock(key));
    if (block == nullptr) {
        return;
    }
    bool built = false;
    if (handlerGroups.size == 0) {
        built = true;
        BuildRecordTree();
    }
    // These reads follow BuildRecordTree and retain their original order.
    const unsigned packed = block->payloadEncoding;
    const unsigned wanted = block->recordNameHash;
    void* const payload = block + 1;
    if (wanted != 0) {
        auto& tree = static_cast<volatile HandlerTree&>(handlerGroups);
        auto* const head = tree.head;
        auto* node = head->left;
        if (node != head) {
            do {
                auto* const record = reinterpret_cast<GameplayObject*>(node->value.key);
                const char* const name = *static_cast<const char* const*>(RecordNameValue(record));
                if (wanted == HashString(name)) {
                    // 5f9523 repeats the value/default lookup, but does not
                    // dereference the returned string pointer this time.
                    (void)RecordNameValue(record);
                    dispatchKey = reinterpret_cast<unsigned>(record);
                    break;
                }
                HandlerTree::Next<stl::Node24Vector>(&node);
            } while (node != tree.head);
        }
    }
    if ((packed >> 16) != 0) {
        void* const host = lua::LuaRuntime::Current()->Interpreter();
        void* persistent = object.attributes.ValuePointer(0xe4542e9bu, 0);
        if (persistent == nullptr) {
            persistent = attrib::DefaultValuePtr(1);
        }
        // Preserve the original SETE AL argument, including the pointer's high
        // bytes, at this remaining payload boundary.
        const unsigned transient = (reinterpret_cast<unsigned>(persistent) & ~0xffu) |
            static_cast<unsigned>(*static_cast<const unsigned char*>(persistent) == 0);
        if (lua::PackedTableReader::Read(static_cast<lua::ValueStack*>(host),
                static_cast<const unsigned char*>(payload), transient) != 0) {
            static_cast<::nfs::lua::ValueStack*>(host)->PushString(static_cast<const char*>(*reinterpret_cast<void**>(object.attributes.base)));
            static_cast<::nfs::lua::ValueStack*>(host)->Push(-2);
            static_cast<::nfs::lua::ValueStack*>(host)->SetTable(-10000);
            (void)static_cast<::nfs::lua::ValueStack*>(host)->SetTop(-2);
            luaRegistered = 1;
        }
    }
    if (built) {
        ClearHandlerGroups();
    }
}

}  // namespace nfs::race
