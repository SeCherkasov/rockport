#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/libraries/library_tables.h"
#include "game/lua/memory/user_data.h"
#include "game/lua/values/object_access.h"
#include "game/lua/values/object_associations.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/tables/table_access.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }

namespace nfs::lua {
namespace {
Value* Top(ValueStack* state) { return *reinterpret_cast<Value* volatile*>(&state->top); }
void SetTop(ValueStack* state, Value* top) { *reinterpret_cast<Value* volatile*>(&state->top) = top; }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
SharedValues* Shared(ValueStack* state) {
    return *reinterpret_cast<SharedValues* volatile*>(&state->shared);
}
bool SameText(const volatile char* left, const volatile char* right) {
    for (;;) {
        const char next = *left;
        if (next != *right) return false;
        if (next == 0) return true;
        ++left;
        ++right;
    }
}
struct __attribute__((may_alias)) MetatableHeader {
    unsigned char unknown00[8];
    volatile unsigned metatable;
};
struct __attribute__((may_alias)) SharedDefaults {
    unsigned char unknown00[0x34];
    volatile Value metatable;
};
struct __attribute__((may_alias)) KeyPair { unsigned key; volatile unsigned value; };
static_assert(offsetof(MetatableHeader, metatable) == 8);
static_assert(offsetof(SharedDefaults, metatable) == 0x34);
}

void* UserDataBindings::AllocateAndPush(ValueStack* state, unsigned size) {
    ValueStack* volatile heldState = state;
    UserData* const block = UserData::Create(heldState, size);
    volatile Value* const value = Top(heldState);
    value->payload = reinterpret_cast<unsigned>(block);
    value->kind = 7;
    SetTop(heldState, Offset(Top(heldState), 8));
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + 0x10u);
}

struct UserDataBindings::TypeArguments {
    ValueStack* volatile state;
    volatile int index;
    const char* volatile name;
};

const char* UserDataBindings::ReadTypeName(ValueStack* state) {
    auto* const value = Offset(Top(state), 0xfffffff8u);
    if (value == nullptr) return nullptr;
    const volatile Value* const read = value;
    if (read->kind != 4 && ScalarTextConversion::ConvertNumber(state, value) == 0)
        return nullptr;
    return reinterpret_cast<const char*>(read->payload + 0x10u);
}

void* UserDataBindings::MatchTypeIncoming(TypeArguments* arguments) {
    static_assert(sizeof(TypeArguments) == 12);
    static_assert(offsetof(TypeArguments, name) == 8);
    ValueStack* volatile state = arguments->state;
    volatile int index = arguments->index;
    if (ObjectAssociations::PushMetatable(state, index) == 0) return nullptr;
    Value* const copy = Offset(Top(state), 0xfffffff8u);
    void* const names = reinterpret_cast<void*>(
        static_cast<const volatile SharedValues*>(Shared(state))->registry.payload);
    const auto* const found = static_cast<const volatile Value*>(TableKeyLookup::Lookup(reinterpret_cast<TableStorage*>(names),
        reinterpret_cast<const Value*>(copy)));
    // Publishing the tag may change an aliased source payload.
    static_cast<volatile Value*>(copy)->kind = found->kind;
    static_cast<volatile Value*>(copy)->payload = found->payload;
    const char* const actual = ReadTypeName(state);
    const bool matches = actual != nullptr && SameText(actual, arguments->name);
    SetTop(state, Offset(Top(state), 0xfffffff8u));
    return matches ? ObjectAccess::UserDataPointer(state, index) : nullptr;
}

unsigned UserDataBindings::ResolveKey(ValueStack* state, int index) {
    const volatile Value* value;
    if (index > 0) {
        const unsigned base = reinterpret_cast<unsigned>(
            *reinterpret_cast<Value* volatile*>(&state->base));
        const unsigned address = base + static_cast<unsigned>(index) * 8u - 8u;
        if (address >= reinterpret_cast<unsigned>(Top(state))) return 0;
        value = reinterpret_cast<const volatile Value*>(address);
    } else {
        value = state->PseudoIndex(index);
    }
    if (value == nullptr) return 0;
    const unsigned kind = value->kind;
    unsigned payload;
    if (kind == 2) payload = value->payload;
    else if (kind == 7) payload = value->payload + 0x10u;
    else return 0;
    if (payload == 0) return 0;
    const unsigned key = *reinterpret_cast<const volatile unsigned*>(payload);
    if (key == 0) return 0;
    const unsigned count = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092FEB0,
        offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
    const unsigned first = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0092FEB0,
        offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    const auto* pair = static_cast<const KeyPair*>(stl::FindPairByKey_5d51f0(
        reinterpret_cast<const void*>(first), reinterpret_cast<const void*>(first + count * 8u), key));
    return pair == nullptr ? 0 : pair->value;
}

void UserDataBindings::AttachTopMetatable(ValueStack* state) {
    Value* const top = Top(state);
    const volatile Value* meta = Offset(top, 0xfffffff8u);
    if (meta->kind == 0) meta = &reinterpret_cast<SharedDefaults*>(Shared(state))->metatable;
    const volatile Value* const object = Offset(top, 0xfffffff0u);
    const unsigned kind = object->kind;
    if (kind == 5 || kind == 7) {
        auto* const header = reinterpret_cast<MetatableHeader*>(object->payload);
        header->metatable = meta->payload;
    }
}

unsigned UserDataBindings::PublishGlobal(ValueStack* state, const char* name,
                                          const UserDataGlobalArguments& arguments) {
    state->PushString(name);
    UserData* const box = UserData::Create(state, 4);
    volatile Value* const value = Top(state);
    const char* const metatable = arguments.metatable;
    value->kind = 7;
    value->payload = reinterpret_cast<unsigned>(box);
    SetTop(state, Offset(Top(state), 8));
    void* const object = arguments.object;
    *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(box) + 0x10u) = object;
    LibraryTables::EnsureSelfIndexed(state, metatable);
    AttachTopMetatable(state);
    Value* const popped = Offset(Top(state), 0xfffffff8u);
    SetTop(state, popped);
    TableWriteArguments write{state, reinterpret_cast<unsigned>(&state->globals),
        Offset(popped, 0xfffffff0u), Offset(popped, 0xfffffff8u)};
    TableAccess::Set(write);
    Value* const finished = Offset(Top(state), 0xfffffff0u);
    SetTop(state, finished);
    return reinterpret_cast<unsigned>(finished);
}
}
