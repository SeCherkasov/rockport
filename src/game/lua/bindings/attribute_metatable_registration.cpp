#include "game/lua/bindings/attribute_metatable_registration.h"
#include "game/lua/bindings/runtime_attribute_access.h"
#include "game/lua/libraries/library_tables.h"
#include "game/lua/memory/closure.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/tables/table_access.h"
#include "game/lua/values/value_comparison.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
int ArrayInfoIndex_61bf00(void* state);
int ArrayInfoIsParent_61c0f0(void* state);
}

namespace nfs::lua {
namespace {

// ArrayInfo is read-only. Its write callback reports zero Lua results.
__attribute__((naked, noipa)) int IgnoreArrayInfoAssignment(ValueStack*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}

class RegistrationSession final {
public:
    explicit RegistrationSession(ValueStack* state) : state_(state) {}

    void RegisterRuntimeInstance() {
        LibraryTables::EnsureSelfIndexed(state_,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4454)), 7,
                reinterpret_cast<void*>(&RuntimeAttributeAccess::Read), false);
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4448)), 10,
                reinterpret_cast<void*>(&RuntimeAttributeAccess::Write), false);
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4430)), 4,
                reinterpret_cast<void*>(&ValueComparison::RuntimeInstanceEqual), true);
    }

    void RegisterArrayInfo() {
        LibraryTables::EnsureSelfIndexed(state_,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A475C)));
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4454)), 7,
                reinterpret_cast<void*>(&attrib::ArrayInfoIndex_61bf00), false);
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4448)), 10,
                reinterpret_cast<void*>(&IgnoreArrayInfoAssignment), false);
        Install(reinterpret_cast<const char*>(NFS_AT(rdata_008A4430)), 4,
                reinterpret_cast<void*>(&attrib::ArrayInfoIsParent_61c0f0), true);
    }

private:
    void PushKey(const char* name, unsigned length) {
        // Interning can visit the stack: publish the kind first and retain
        // this destination even if the callback changes the current top.
        auto* const key = static_cast<volatile Value*>(Stack().top);
        key->kind = 4;
        InternedString* const string = InternedString::Intern(state_, name, length);
        key->payload = reinterpret_cast<unsigned>(string);
    }

    void PushAccessor(void* callback) {
        // Complete the preceding key before allocating the closure.
        Stack().top = Offset(Stack().top, 8u);
        NativeClosure* const closure = NativeClosure::Create(state_, 0);
        closure->function = callback;
        auto* const slot = static_cast<volatile Value*>(Stack().top);
        slot->payload = reinterpret_cast<unsigned>(closure);
        slot->kind = 6;
        Stack().top = Offset(Stack().top, 8u);
    }

    void Install(const char* name, unsigned length, void* callback, bool last) {
        PushKey(name, length);
        PushAccessor(callback);
        Value* const top = Stack().top;
        TableWriteArguments store{state_, reinterpret_cast<unsigned>(Offset(top, 0u - 24u)),
                                  Offset(top, 0u - 16u), Offset(top, 0u - 8u)};
        TableAccess::Set(store);
        // The last accessor also consumes its metatable. Sample top again
        // after the store, rather than restoring the earlier pointer.
        Stack().top = Offset(Stack().top, 0u - (last ? 24u : 16u));
    }

    volatile ValueStack& Stack() const { return *state_; }
    ValueStack* const state_;
};

} // namespace

void NFS_STDCALL AttributeMetatableRegistration::Register(ValueStack* state) {
    RegistrationSession session(state);
    session.RegisterRuntimeInstance();
    session.RegisterArrayInfo();
}

} // namespace nfs::lua
