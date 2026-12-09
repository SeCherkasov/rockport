#include "game/sim/system.h"
#include "game/sim/system_task_registration_arguments.h"
#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/instances/default_value.h"
#include "game/memory/pools/fast_memory.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) TaskDefinition {
    unsigned unk_00;
    unsigned unk_04;
    unsigned key;
    unsigned present;
};
static_assert(sizeof(TaskDefinition) == 16);
static_assert(offsetof(TaskDefinition, key) == 8);
}

unsigned SimSystem::AddTaskEncoded(const unsigned* key, unsigned levelBits,
                                  unsigned receiver, unsigned rateBits, unsigned flags) {
    SystemTaskArguments arguments{key, levelBits, receiver, rateBits, flags};
    SystemTaskReply reply{reinterpret_cast<unsigned>(this), 0};
    return AddTaskArguments(arguments, reply);
}

// 0x006ED0F0: normalize before either the capacity gate or the definition walk.
unsigned SimSystem::NormalizeTaskInputs(SystemTaskArguments& arguments,
                                        SystemTaskReply& reply) {
    const unsigned short levelStatus = detail::CompareTaskFloat(
        arguments.levelBits, NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    const unsigned selectedLevel = (levelStatus & 0x0500u) == 0x0100u
        ? arguments.levelBits : 0x3f800000u;
    const unsigned short rateStatus = detail::CompareTaskFloat(
        arguments.rateBits, NFS_OBJ(sharedFloatZero));
    if ((rateStatus & 0x4100u) == 0) {
        const unsigned rate = arguments.rateBits;
        reply.ecx = rate;
        arguments.levelBits = rate;
    } else {
        arguments.levelBits = 0;
    }
    return selectedLevel;
}

// Hold the initial walk bound, but reload the attributes and caller key for
// each definition. A missing current entry uses the accepted default record.
bool SimSystem::FindTaskPriority(SystemTaskArguments& arguments,
                                  SystemTaskReply& reply, unsigned& priority) const {
    auto* records = reinterpret_cast<attrib::Array*>(
        static_cast<const volatile SimSystem*>(this)->attributes.base);
    reply.ecx = reinterpret_cast<unsigned>(records);
    const unsigned count = records->Count();
    unsigned offset = 0;
    for (unsigned index = 0; index < count; ++index, offset += sizeof(TaskDefinition)) {
        records = reinterpret_cast<attrib::Array*>(
            static_cast<const volatile SimSystem*>(this)->attributes.base);
        const auto* definition = static_cast<const volatile TaskDefinition*>(
            index < records->Count()
                ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(records) + 8u + offset)
                : attrib::DefaultValuePtr(sizeof(TaskDefinition)));
        const unsigned* const key = arguments.key;
        const unsigned recordKey = definition->key;
        reply.edx = reinterpret_cast<unsigned>(key);
        reply.ecx = recordKey;
        const bool matches = *reinterpret_cast<const volatile unsigned*>(key) == recordKey;
        const unsigned present = definition->present;
        if (!matches || present == 0) continue;
        priority = index;
        return true;
    }
    return false;
}

// Allocation may observe or change caller cells: flags, normalized rate and
// receiver are deliberately read afterwards, in that order.
unsigned SimSystem::ConstructRegisteredTask(unsigned priority, unsigned selectedLevel,
                                            SystemTaskArguments& arguments,
                                            SystemTaskReply& reply) {
    void* const storage = memory::FastMem::Global().Allocate(sizeof(SimTask), nullptr);
    if (storage == nullptr) {
        // Native 6ED1F3 deliberately reads null+20 after allocation failure.
        return *OpaqueAt<volatile unsigned>(0x20u);
    }
    const unsigned flags = arguments.flags;
    const unsigned rate = arguments.levelBits;
    const unsigned receiver = arguments.receiver;
    const SystemTaskConstructionWords words{priority, selectedLevel, receiver, rate, flags};
    SimTask* const task = ConstructSystemTaskWords(storage, &words, &reply);
    return static_cast<const volatile SimTask*>(task)->identifier;
}

unsigned SimSystem::AddTaskArguments(SystemTaskArguments& arguments, SystemTaskReply& reply) {
    const unsigned selectedLevel = NormalizeTaskInputs(arguments, reply);
    if (TaskQueue::Count() >= 1000u) return 0;
    unsigned priority;
    if (!FindTaskPriority(arguments, reply, priority)) return 0;
    return ConstructRegisteredTask(priority, selectedLevel, arguments, reply);
}
}  // namespace nfs::sim
