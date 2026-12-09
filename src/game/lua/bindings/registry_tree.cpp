#include "game/attrib/database/current_database.h"
#include "game/lua/bindings/registry_lifecycle.h"

#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL Find_61d420(void* self, const unsigned* key);
}
namespace nfs::str { int Compare(const char* left, const char* right); }

namespace nfs::lua {
namespace attribute_binding_entries {
void PushFloat() __asm__(NFS_ASM_CODE(6332912));
void PushDouble() __asm__(NFS_ASM_CODE(6332992));
void PushInt64() __asm__(NFS_ASM_CODE(6333072));
void PushInt32() __asm__(NFS_ASM_CODE(6333152));
void PushInt16() __asm__(NFS_ASM_CODE(6333232));
void PushInt8() __asm__(NFS_ASM_CODE(6333312));
void PushUInt64() __asm__(NFS_ASM_CODE(6333392));
void PushUInt32() __asm__(NFS_ASM_CODE(6333520));
void PushUInt16() __asm__(NFS_ASM_CODE(6333616));
void PushUInt8() __asm__(NFS_ASM_CODE(6333696));
void PushChar() __asm__(NFS_ASM_CODE(6393056));
void PushBoolean() __asm__(NFS_ASM_CODE(6333776));
void PushText() __asm__(NFS_ASM_CODE(6392992));
void PublishInstance() __asm__(NFS_ASM_CODE(6393184));
void PushStringKey() __asm__(NFS_ASM_CODE(6392912));
} // namespace attribute_binding_entries
namespace {
// These cdecl entries share an address representation, not a request type.
// Dispatch owns the native argument and calls the selected entry separately.
using ProcedureAddress = void (*)();
struct ProcedureDescription {
    const char* volatile name;
    ProcedureAddress volatile handler;
    unsigned volatile metadata;
};
static_assert(sizeof(ProcedureDescription) == 0x0c);
static_assert(offsetof(ProcedureDescription, handler) == 4);
static_assert(offsetof(ProcedureDescription, metadata) == 8);
constexpr unsigned kProcedureCount = 16;

constinit ProcedureDescription procedureDescriptions[] = {
    {"EA::Reflection::Float", &attribute_binding_entries::PushFloat, 0},
    {"EA::Reflection::Double", &attribute_binding_entries::PushDouble, 0},
    {"EA::Reflection::Int64", &attribute_binding_entries::PushInt64, 0},
    {"EA::Reflection::Int32", &attribute_binding_entries::PushInt32, 0},
    {"EA::Reflection::Int16", &attribute_binding_entries::PushInt16, 0},
    {"EA::Reflection::Int8", &attribute_binding_entries::PushInt8, 0},
    {"EA::Reflection::UInt64", &attribute_binding_entries::PushUInt64, 0},
    {"EA::Reflection::UInt32", &attribute_binding_entries::PushUInt32, 0},
    {"EA::Reflection::UInt16", &attribute_binding_entries::PushUInt16, 0},
    {"EA::Reflection::UInt8", &attribute_binding_entries::PushUInt8, 0},
    {"EA::Reflection::Char", &attribute_binding_entries::PushChar, 0},
    {"EA::Reflection::Bool", &attribute_binding_entries::PushBoolean, 0},
    {"EA::Reflection::Text", &attribute_binding_entries::PushText, 0},
    {"GCollectionKey", &attribute_binding_entries::PublishInstance, 0},
    {"Attrib::RefSpec", &attribute_binding_entries::PublishInstance, 0},
    {"Attrib::StringKey", &attribute_binding_entries::PushStringKey, 0},
};
static_assert(sizeof(procedureDescriptions) ==
              kProcedureCount * sizeof(ProcedureDescription));

const ProcedureDescription* ProcedureDescriptions() {
    return procedureDescriptions;
}
struct ProcedurePair {
    unsigned volatile first;
    unsigned volatile second;
};
}

void BindingRegistry::Populate() {
    auto* const table = &static_cast<attrib::Database* volatile&>(::nfs::attrib::CurrentDatabase());
    const auto* const descriptions = ProcedureDescriptions();
    unsigned index = 0;
    unsigned count = (*table)->ValueTypeCount();
    while (index < count) {
        const volatile attrib::ValueType* const entry =
            (*table)->ValueTypeByTag(static_cast<unsigned short>(index));
        unsigned key = entry->key;
        auto* const value = static_cast<ProcedurePair*>(stl::Find_61d420(&procedures, &key));
        value->first = 0;
        value->second = 0;
        for (unsigned record = 0; record != kProcedureCount; ++record) {
            // The entry name precedes the description name in native loads.
            const char* const name = entry->name;
            const auto& description = descriptions[record];
            const char* const candidate = description.name;
            if (str::Compare(candidate, name) == 0) {
                value->first = reinterpret_cast<unsigned>(description.handler);
                value->second = description.metadata;
                break;
            }
        }
        // Count belongs to the live database, including after the last entry.
        const attrib::Database* const database = *table;
        ++index;
        count = database->ValueTypeCount();
    }
}

void BindingRegistry::Clear() {
    using Traits = stl::Node1c;
    using Node = stl::NodeOf<Traits>;
    auto* const tree = reinterpret_cast<stl::TreeOf<Traits>*>(&procedures);
    auto* const head = reinterpret_cast<Node*>(procedures.head);
    Node* where;
    Named<decltype(stl::EraseRange<Traits>)>(&stl::EraseRange<Traits>)(
        tree, &where, head->left, head);
    // Erase callbacks may replace the sentinel. Free the current one.
    void* const current = procedures.head;
    if (current != nullptr) memory::PoolFree(current, 0x1c, nullptr);
    procedures.head = nullptr;
    procedures.size = 0;
}

}  // namespace nfs::lua
