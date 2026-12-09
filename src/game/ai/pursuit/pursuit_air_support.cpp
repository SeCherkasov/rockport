#include "game/attrib/database/attribute_entries.h"
#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using OptionCount = int NFS_THISCALL(void* support);
using DefaultValue = void*(unsigned size);
using FindInterface = void* NFS_THISCALL(void* registry, unsigned key);
using SupportAttributes = void* NFS_THISCALL(void* support);
struct AirSupportTable { void* unknown00[5]; SupportAttributes* attributes; };
struct __attribute__((may_alias)) AirSupportFace { AirSupportTable* volatile table; };
struct __attribute__((may_alias)) SupportController {
    void* unknown00;
    void* volatile registry;
};
static_assert(offsetof(AirSupportTable, attributes) == 0x14);
static_assert(offsetof(SupportController, registry) == 4);
constexpr unsigned airSupportOptions = 0x3c6dbcb3u;
constexpr int helicopterKind = 2;

unsigned BooleanByte(unsigned reply, unsigned value) {
    return (reply & 0xffffff00u) | value;
}
}  // namespace

unsigned AIPursuit::ScanAirSupportOptions(void* support) {
    unsigned index = 0;
    // Count is live: every option callback can change the available options.
    int count = CodeAt<OptionCount>(0x00403580u)(support);
    while (static_cast<int>(index) < count) {
        const int* option = static_cast<const int*>(::nfs::attrib::GetValuePtr(
            support, airSupportOptions, static_cast<int>(index)));
        if (option == nullptr)
            option = static_cast<const int*>(Named<DefaultValue>(
                &attrib::DefaultValuePtr)(0x0cu));
        if (*static_cast<const volatile int*>(option) == helicopterKind)
            return BooleanByte(reinterpret_cast<unsigned>(option), 1u);
        index += 1u;
        count = CodeAt<OptionCount>(0x00403580u)(support);
    }
    // Native changes only AL, including a nonpositive initial count.
    return BooleanByte(static_cast<unsigned>(count), 0u);
}

unsigned AIPursuit::AirSupportAvailabilityReply() {
    // Share only the two target callbacks and the held controller query.
    // This operation reads slot +14, distinct from FindLevelAttributes +10.
    auto* const controller = static_cast<SupportController*>(QueryTargetController());
    void* support = nullptr;
    if (controller != nullptr) {
        void* const registry = controller->registry;
        auto* const level = static_cast<AirSupportFace*>(Named<FindInterface>(
            &stl::SortedFindValue8)(registry, CodeAddress(0x004037e0u)));
        if (level != nullptr) support = level->table->attributes(level);
    }
    return ScanAirSupportOptions(support);
}

__attribute__((force_align_arg_pointer, noipa))
unsigned NFS_THISCALL AIPursuit::AirSupportAvailabilityEntry(IPursuitPrefix* face) {
    auto* const pursuit = reinterpret_cast<AIPursuit*>(
        reinterpret_cast<unsigned>(face) - 0x48u);
    return pursuit->AirSupportAvailabilityReply();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004195f0, nfs::ai::AIPursuit::AirSupportAvailabilityEntry);
NFS_DIAGNOSTIC_CODE(0x004195f0, nfs::ai::AIPursuit::AirSupportAvailabilityEntry);
