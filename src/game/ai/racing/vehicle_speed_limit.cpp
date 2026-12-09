#include "game/ai/racing/vehicle_speed_limit.h"
#include "core/hook.h"
#include "game/math/calculation.h"

#include <cstddef>

namespace nfs::ai {
namespace {
using ReadInterface = void* NFS_THISCALL(void*);
using ReadLimit = math::Calculation NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) VehicleTable {
    void* unk_00[43];
    ReadInterface* volatile face;
};
struct __attribute__((may_alias)) Vehicle { VehicleTable* volatile table; };
struct __attribute__((may_alias)) LimitTable {
    void* unk_00[30];
    ReadLimit* volatile read;
};
struct __attribute__((may_alias)) LimitInterface { LimitTable* volatile table; };
static_assert(offsetof(VehicleTable, face) == 43 * sizeof(void*));
static_assert(offsetof(LimitTable, read) == 30 * sizeof(void*));
static_assert(offsetof(VehicleSpeedLimitState, value) == 4);

#if defined(__i386__)
// Native 407BA0 also exposes the provider's EAX high word, then FNSTSW AX.
// The typed long-double result alone cannot describe that physical reply.
__attribute__((always_inline)) inline long double ReadWithReply(
    LimitInterface* face, ReadLimit* read, unsigned key, unsigned& reply) {
    long double answer;
    asm volatile("subl $12,%%esp\n\tpushl %[key]\n\tmovl %[face],%%ecx\n\t"
                 "call *%[read]\n\taddl $12,%%esp"
                 : "=a"(reply), "=t"(answer)
                 : [key] "r"(key), [face] "r"(face), [read] "r"(read)
                 : "ecx", "edx", "cc", "memory", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

__attribute__((always_inline)) inline unsigned StoreNativeMinimum(
    volatile float& limit, volatile unsigned& scratch, long double answer,
    unsigned reply) {
    // Keep the actual incoming S4 write and its F32 reload, even if aliased.
    asm volatile("flds %[limit]\n\tfsts %[scratch]\n\tfcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
                 "fstp %%st(0)\n\tflds %[scratch]\n\t1: fstps %[limit]"
                 : "+&a"(reply), [limit] "+m"(limit), [scratch] "=m"(scratch)
                 : "t"(answer) : "cc", "memory", "st", "st(1)");
    return reply;
}

__attribute__((always_inline)) inline void StoreCapturedMinimum(
    volatile float& limit, long double answer) {
    // 40EDD0 reloads its accumulator, not 407BA0's incoming scratch cell.
    asm volatile("flds %[limit]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
                 "testb $5,%%ah\n\tjp 1f\n\tfstp %%st(0)\n\t"
                 "flds %[limit]\n\t1: fstps %[limit]"
                 : [limit] "+m"(limit) : "t"(answer)
                 : "eax", "cc", "memory", "st", "st(1)");
}
#endif
}  // namespace

#if defined(__i386__)
unsigned VehicleSpeedLimit::LowerArguments(
    volatile VehicleSpeedLimitState* state, volatile unsigned* vehicleHome) {
    auto* const vehicle = reinterpret_cast<Vehicle*>(*vehicleHome);
    auto* const face = static_cast<LimitInterface*>(vehicle->table->face(vehicle));
    if (face == nullptr) return 0;
    // 407BB3 reads key after slotAC; 407BB5 fetches the table before the S4 store.
    const unsigned key = state->key;
    LimitTable* const table = face->table;
    *vehicleHome = key;
    unsigned reply;
    const long double answer = ReadWithReply(face, table->read, key, reply);
    return StoreNativeMinimum(state->value, *vehicleHome, answer, reply);
}

#endif
void VehicleSpeedLimit::Lower(volatile VehicleSpeedLimitState* state, void* vehicle) {
#if defined(__i386__)
    unsigned scratch = reinterpret_cast<unsigned>(vehicle);
    LowerArguments(state, &scratch);
#else
    auto* source = static_cast<Vehicle*>(vehicle);
    auto* face = static_cast<LimitInterface*>(source->table->face(source));
    if (face != nullptr) {
        const auto candidate = face->table->read(face, state->key);
        const float current = state->value;
        state->value = current < candidate ? current : static_cast<float>(candidate);
    }
#endif
}

void VehicleSpeedLimit::LowerCapturedKey(volatile float& limit, unsigned key, void* vehicle) {
    auto* const source = static_cast<Vehicle*>(vehicle);
    auto* const face = static_cast<LimitInterface*>(source->table->face(source));
    if (face == nullptr) return;
    const auto answer = face->table->read(face, key);
#if defined(__i386__)
    StoreCapturedMinimum(limit, answer);
#else
    const float current = limit;
    limit = current < answer ? current : static_cast<float>(answer);
#endif
}

#if defined(__i386__)
unsigned NFS_THISCALL VehicleSpeedLimit::LowerNative(
    volatile VehicleSpeedLimitState*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $12,%%esp\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "addl $20,%%esp\n\tret $4"
                 : : "i"(&LowerArguments) : "memory");
}
#endif
}  // namespace nfs::ai

#if defined(__i386__)
NFS_BIND_CODE(0x00407ba0, nfs::ai::VehicleSpeedLimit::LowerNative);
NFS_DIAGNOSTIC_CODE(0x00407ba0, nfs::ai::VehicleSpeedLimit::LowerNative);
#endif
