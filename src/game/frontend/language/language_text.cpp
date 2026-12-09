#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/fe_object_callback_dispatch.h"
#include "game/race/parameters/race_parameters.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void PublishField_515c00(void* field, unsigned key);
}

namespace nfs::frontend::language {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct TextKeyVisitor {
    FEObjectCallbackDispatch dispatch;
    unsigned key;
};
static_assert(sizeof(TextKeyVisitor) == 8);
static_assert(offsetof(TextKeyVisitor, dispatch) == 0);
static_assert(offsetof(TextKeyVisitor, key) == 4);

struct GroupPublication {
    void* name;
    void* object;
    TextKeyVisitor visitor;
    bool armed;
};

void VisitGroup(void* payload) {
    auto& state = *static_cast<GroupPublication*>(payload);
    void* const package = LookupName(NFS_OBJ(publishedFrontendController),
        static_cast<const char*>(state.name));
    static_cast<FEPackage*>(package)->VisitChildren(state.object, &state.visitor);
    state.armed = false;
}

void ReleaseVisitor(void* payload) {
    auto& state = *static_cast<GroupPublication*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native state0 -> -1 action 86E880 invokes the accepted base reset.
        state.visitor.dispatch.RestoreBaseDispatch();
    }
}

__attribute__((noinline)) void PublishTextKey(void* name,
    const volatile unsigned& objectKey, const volatile unsigned& textKey) {
    if (name == nullptr) {
        return;
    }
    void* const package = LookupName(NFS_OBJ(publishedFrontendController),
        static_cast<const char*>(name));
    if (package == nullptr) {
        return;
    }
    auto* const object = static_cast<unsigned char*>(FindByMatcher(package,
        reinterpret_cast<const void*>(objectKey)));
    if (object == nullptr) {
        return;
    }
    const unsigned kind = *reinterpret_cast<volatile unsigned*>(object + 0x18);
    if (kind == 5) {
        GroupPublication state;
        state.name = name;
        state.object = object;
        state.visitor.dispatch.table = NFS_AT(languageKeyVisitorTable);
        state.visitor.key = textKey;
        state.armed = true;
        platform::RunWithRuntimeCleanup(VisitGroup, ReleaseVisitor, &state);
    } else if (kind == 2) {
        PublishField_515c00(object, textKey);
    }
}

__attribute__((noinline)) unsigned BuildEventTextKey(
    const char* const volatile& prefix, void* race) {
    char text[0x40];
    // Native formatting leaves the unused tail opaque. This output-memory
    // boundary defines those scratch bytes for C++ without writing or zeroing.
    asm volatile("" : "=m"(text) : : "memory");
    const char* const event = static_cast<const ::nfs::race::RaceParameters*>(race)->EventID();
    str::FormatIgnoringSize(text, 0x40,
        reinterpret_cast<const char*>(NFS_AT(joinedNamesFormat)), prefix, event);
    auto* const bytes = reinterpret_cast<volatile unsigned char*>(text);
    for (unsigned index = 0; index != sizeof(text); ++index) {
        if (bytes[index] == '.') {
            bytes[index] = '_';
        }
    }
    return str::HashUpperUnsigned(text);
}

}  // namespace

// Hold the package name; borrow the original second/third physical words so
// lookups can modify their later values exactly as the native packet permits.
__attribute__((naked)) void SetObjectTextKey(void*, unsigned, unsigned) {
    asm volatile(
        "mov 4(%%esp), %%eax\n\t"
        "lea 8(%%esp), %%edx\n\t"
        "lea 12(%%esp), %%ecx\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [body] "i"(&PublishTextKey) : "memory");
}

// The race pointer is held before EventID; prefix is read from its original
// cell only after that callback. The complete unsigned hash is returned.
__attribute__((naked)) unsigned EventTextKey(const char*, void*) {
    asm volatile(
        "mov 8(%%esp), %%eax\n\t"
        "lea 4(%%esp), %%edx\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : [body] "i"(&BuildEventTextKey) : "memory");
}

const char* CurrentName() {
    const int selected = *reinterpret_cast<volatile int*>(NFS_AT(data_008FB574));
    const char* const stored =
        *reinterpret_cast<const char* volatile*>(NFS_AT(bss_00982D20));
    return selected == -1
        ? reinterpret_cast<const char*>(NFS_AT(rdata_008ADF48)) : stored;
}

}  // namespace nfs::frontend::language

NFS_BIND_CODE(0x00525220, nfs::frontend::language::SetObjectTextKey);
NFS_DIAGNOSTIC_CODE(0x00525220, nfs::frontend::language::SetObjectTextKey);
NFS_BIND_CODE(0x0056e560, nfs::frontend::language::EventTextKey);
NFS_DIAGNOSTIC_CODE(0x0056e560, nfs::frontend::language::EventTextKey);
NFS_BIND_CODE(0x006cbb20, nfs::frontend::language::CurrentName);
NFS_DIAGNOSTIC_CODE(0x006cbb20, nfs::frontend::language::CurrentName);
