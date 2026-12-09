#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/runtime_instance_publication.h"
#include "game/lua/memory/user_data.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL HeadOrNull_452d00(void*);
void* NFS_THISCALL FindByTrimmedKey_5e2850(const void*, const unsigned*, unsigned char);
}
namespace nfs::lua {

namespace {
Value* Next(Value* value) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + 8u);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
}

void RuntimeInstancePublication::PublishObject(RuntimeInstanceContext& context,
                                              void* instance) {
    ValueStack* const state = context.state;
    if (instance == nullptr) {
        static_cast<volatile Value*>(Stack(state).top)->kind = 0;
        Stack(state).top = Next(Stack(state).top);
        return;
    }
    UserData* const block = UserData::Create(state, 4);
    volatile Value* const top = Stack(state).top;
    top->kind = 7;
    top->payload = reinterpret_cast<unsigned>(block);
    // Publishing either word may change an aliased top; advance its fresh value.
    Stack(state).top = Next(Stack(state).top);
    *static_cast<void* volatile*>(block->Payload()) = instance;
    // Allocation and publication can change the request's state field.
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(context.state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
}

void RuntimeInstancePublication::PublishIncoming(RuntimeInstanceContext* context,
                                                unsigned volatile* keyCell) {
    // Native 618D6E reuses the original incoming word as the lookup key cell.
    const unsigned key = reinterpret_cast<unsigned>(
        attrib::HeadOrNull_452d00(context->keySource));
    *keyCell = key;
    const unsigned flags = context->flags;
    void* const owner = context->connectionOwner;
    void* const instance = attrib::FindByTrimmedKey_5e2850(
        owner, const_cast<const unsigned*>(keyCell), static_cast<unsigned char>(flags));
    PublishObject(*context, instance);
}

} // namespace nfs::lua
