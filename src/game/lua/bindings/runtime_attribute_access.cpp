#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/values/object_associations.h"
#include "game/lua/memory/user_data.h"
#include "game/lua/bindings/runtime_attribute_access.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/library/argument_validation.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/hash.h"
#include "platform/runtime_cleanup.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL FindByTrimmedKey_5e2850(const void*, const unsigned*, unsigned char);
void* NFS_THISCALL HeadOrNull_452d00(void*);
}
namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) ReadRequest {
    ValueStack* volatile state;
    void* volatile instance;
    attrib::EntryCursor* volatile cursor;
    unsigned volatile reserved;
};
struct __attribute__((may_alias)) WriteRequest {
    ValueStack* volatile state;
    void* volatile instance;
    attrib::EntryCursor* volatile cursor;
    unsigned volatile reserved;
    int volatile index;
};
static_assert(sizeof(ReadRequest) == 16);
static_assert(sizeof(WriteRequest) == 20);
static_assert(offsetof(ReadRequest, cursor) == 8);
static_assert(offsetof(WriteRequest, index) == 16);
struct __attribute__((may_alias)) Word { unsigned volatile value; };
unsigned WordAt(const void* object, unsigned offset) {
    return reinterpret_cast<const Word*>(reinterpret_cast<unsigned>(object) + offset)->value;
}
void SetWord(void* object, unsigned offset, unsigned value) {
    reinterpret_cast<Word*>(reinterpret_cast<unsigned>(object) + offset)->value = value;
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
Value* Advance(Value* value) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + 8u);
}
const char* RuntimeName() { return reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)); }
const char* ArrayName() { return reinterpret_cast<const char*>(NFS_AT(rdata_008A475C)); }
void* Registry() {
    return BindingRegistryStorage();
}
void PushNil(ValueStack* state) {
    Slot(Stack(state).top).kind = 0;
    Stack(state).top = Advance(Stack(state).top);
}
using RegistryNode = stl::NodeOf<stl::Node1c>;
RegistryNode* FindHandler(void* registry, const unsigned* key) {
    RegistryNode* found;
    auto* const tree = reinterpret_cast<stl::TreeOf<stl::Node1c>*>(
        reinterpret_cast<unsigned>(registry) + 4u);
    stl::Find<stl::Node1c>(tree, &found, key);
    return found;
}
} // namespace

struct RuntimeAttributeAccess::Operation {
    ValueStack* state;
    volatile unsigned* argument;
    void* instance;
    attrib::EntryCursor cursor;
    volatile bool cursorArmed;
};

const char* RuntimeAttributeAccess::ArgumentName(ValueStack* state) {
    auto* const value = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(Stack(state).base) + 8u);
    if (reinterpret_cast<unsigned>(value) >= reinterpret_cast<unsigned>(Stack(state).top) || value == nullptr)
        return nullptr;
    if (Slot(value).kind != 4 && ScalarTextConversion::ConvertNumber(state, value) == 0)
        return nullptr;
    return reinterpret_cast<const char*>(Slot(value).payload + 16u);
}

void RuntimeAttributeAccess::ResolveInstance(Operation& operation) {
    void* const holder = UserDataBindings::MatchType(operation.state, 1, RuntimeName());
    if (holder == nullptr) {
        LibraryArgumentValidation::RejectArgument(operation.state, 1,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A47D4)));
    }
    operation.instance = reinterpret_cast<void*>(WordAt(holder, 0));
}

int RuntimeAttributeAccess::ReadIncoming(volatile unsigned* argument) {
    Operation operation;
    operation.state = reinterpret_cast<ValueStack*>(argument[0]);
    operation.argument = argument;
    operation.cursorArmed = false;
    platform::RunWithRuntimeCleanup(&ReadAttribute, &ReleaseCursor, &operation);
    return 1;
}
int RuntimeAttributeAccess::WriteIncoming(volatile unsigned* argument) {
    Operation operation;
    operation.state = reinterpret_cast<ValueStack*>(argument[0]);
    operation.argument = argument;
    operation.cursorArmed = false;
    platform::RunWithRuntimeCleanup(&WriteAttribute, &ReleaseCursor, &operation);
    return 0;
}

void RuntimeAttributeAccess::ReleaseCursor(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    if (operation.cursorArmed) {
        operation.cursorArmed = false;
        operation.cursor.Release();
    }
}

void RuntimeAttributeAccess::ReadAttribute(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    ResolveInstance(operation);
    const unsigned key = HashString(ArgumentName(operation.state));
    // Native reuses its original state word as the child lookup's mutable key.
    *operation.argument = key;
    auto* const handle = reinterpret_cast<attrib::CollectionHandle*>(
        reinterpret_cast<unsigned>(operation.instance) + 4u);
    handle->FindCursor(&operation.cursor, key);
    operation.cursorArmed = true;
    if (!operation.cursor.HasEntry()) {
        void* const child = attrib::FindByTrimmedKey_5e2850(operation.instance,
            const_cast<const unsigned*>(operation.argument), 0);
        if (child != nullptr) {
            void* const header = UserData::Create(operation.state, 4);
            Value* const top = Stack(operation.state).top;
            Slot(top).kind = 7;
            Slot(top).payload = reinterpret_cast<unsigned>(header);
            Stack(operation.state).top = Advance(Stack(operation.state).top);
            SetWord(header, 16, reinterpret_cast<unsigned>(child));
            ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(operation.state), RuntimeName());
            ReleaseCursor(&operation);
            return;
        }
    }
    ReadRequest request;
    request.state = operation.state;
    void* const registry = Registry();
    request.cursor = &operation.cursor;
    request.reserved = 0;
    request.instance = operation.instance;
    if (!operation.cursor.HasEntry()) {
        PushNil(request.state);
    } else {
        void* const entry = attrib::HeadOrNull_452d00(request.cursor);
        const auto* const owner = reinterpret_cast<const attrib::Class*>(WordAt(registry, 0));
        const attrib::ClassFieldDesc* const field =
            owner->FindFieldAtOrAfter(reinterpret_cast<unsigned>(entry));
        const auto flags = static_cast<const volatile attrib::ClassFieldDesc*>(field)->flags;
        if ((flags & 1u) != 0) {
            void* const array = UserDataBindings::AllocateAndPush(request.state, 8);
            SetWord(array, 0, reinterpret_cast<unsigned>(request.instance));
            void* const arrayEntry = attrib::HeadOrNull_452d00(request.cursor);
            SetWord(array, 4, reinterpret_cast<unsigned>(arrayEntry));
            ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(request.state), ArrayName());
        } else {
            const unsigned type = request.cursor->TypeKey();
            RegistryNode* const found = FindHandler(registry, &type);
            if (reinterpret_cast<unsigned>(found) == WordAt(registry, 8)) {
                PushNil(request.state);
            } else {
                using Push = void(ReadRequest*);
                auto* const push = reinterpret_cast<Push*>(WordAt(found, 16));
                if (push != nullptr) push(&request);
            }
        }
    }
    ReleaseCursor(&operation);
}

void RuntimeAttributeAccess::WriteAttribute(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    ResolveInstance(operation);
    const unsigned key = HashString(ArgumentName(operation.state));
    auto* const handle = reinterpret_cast<attrib::CollectionHandle*>(
        reinterpret_cast<unsigned>(operation.instance) + 4u);
    handle->FindCursor(&operation.cursor, key);
    void* const registry = Registry();
    operation.cursorArmed = true;
    WriteRequest request;
    request.state = operation.state;
    request.cursor = &operation.cursor;
    request.reserved = 0;
    request.instance = operation.instance;
    request.index = 3;
    *operation.argument = operation.cursor.TypeKey();
    RegistryNode* const found = FindHandler(registry,
        const_cast<const unsigned*>(operation.argument));
    if (reinterpret_cast<unsigned>(found) != WordAt(registry, 8)) {
        using Store = void(WriteRequest*);
        auto* const store = reinterpret_cast<Store*>(WordAt(found, 20));
        if (store != nullptr) store(&request);
    }
    ReleaseCursor(&operation);
}
} // namespace nfs::lua
