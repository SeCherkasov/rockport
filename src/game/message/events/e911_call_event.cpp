#include "game/message/events/e911_call_event.h"
#include "game/message/events/arena.h"

#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}
namespace nfs::math {
void NFS_THISCALL SpreadFrameFromObject(const void*, void*, unsigned char, unsigned char);
}
namespace nfs::message {
void NFS_THISCALL RotateInPlace_61fdc0(void*, const void*);
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = Read<void*>(object);
    return Read<Fn*>(table, offset);
}
using BodyOf = void* NFS_THISCALL(void*);
using BodyPush = void NFS_THISCALL(void*, void*, unsigned);
using BodyScale = long double NFS_THISCALL(void*);
using BodySet = void NFS_THISCALL(void*, void*);

struct Retirement {
    E911CallEvent* self;
    void* gate;
};
struct Vector { unsigned words[3]; };

unsigned BodyVectorMode() {
    return Read<unsigned>(reinterpret_cast<const void*>(NFS_AT(bss_0091DD80)));
}
constexpr unsigned kBodyVectorModeForGatedEvent = 2;

// Keep the scale wide through three separately rounded products. The table
// base is held before the first vector store; its slot is read afterwards.
void ScaleAndPublish(void* body, Vector& vector) {
    const long double scale = Slot<BodyScale>(body, 0x18)(body);
    void* table;
    asm volatile(
        "flds 0(%[vector])\n\t"
        "mov (%[body]),%[table]\n\t"
        "fmul %%st(1),%%st\n\tfstps 0(%[vector])\n\t"
        "flds 4(%[vector])\n\tfmul %%st(1),%%st\n\tfstps 4(%[vector])\n\t"
        "flds 8(%[vector])\n\tfmul %%st(1),%%st\n\tfstps 8(%[vector])\n\t"
        "fstp %%st(0)"
        : [table] "=&r"(table)
        : [vector] "r"(&vector), [body] "r"(body), "t"(scale)
        : "memory", "st", "st(1)");
    BodySet* const publish = Read<BodySet*>(table, 0x8c);
    publish(body, &vector);
}

void ApplyBodyVector(void* payload) {
    auto& retirement = *static_cast<Retirement*>(payload);
    auto* const self = static_cast<volatile E911CallEvent*>(retirement.self);
    if (retirement.gate != nullptr && BodyVectorMode() != kBodyVectorModeForGatedEvent) return;
    const unsigned key = self->field_20;
    if (key == 0) return;

    const unsigned count = Read<Word>(reinterpret_cast<void*>(NFS_AT(bss_0092FEB0)),
                                     __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C));
    const unsigned first = Read<Word>(reinterpret_cast<void*>(NFS_AT(bss_0092FEB0)),
                                     __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04));
    void* const pair = ::nfs::stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first), reinterpret_cast<void*>(first + count * 8u), key);
    if (pair == nullptr) return;
    void* const owner = Read<void*>(pair, 4);
    if (owner == nullptr) return;
    void* const body = Slot<BodyOf>(owner, 0x54)(owner);
    if (body == nullptr) return;

    // Load all three original DWORDs before the first workspace publication.
    const unsigned x = self->vectorBits[0];
    const unsigned y = self->vectorBits[1];
    const unsigned z = self->vectorBits[2];
    Vector vector;
    vector.words[0] = x;
    const unsigned push = self->field_14;
    vector.words[1] = y;
    vector.words[2] = z;
    if (push != 0) {
        Slot<BodyPush>(body, 0xa0)(body, &vector, 0);
    } else if (self->field_18 != 0) {
        void* const source = self->field_24;
        if (source != nullptr) {
            alignas(4) unsigned char frame[0x40];
            ::nfs::math::SpreadFrameFromObject(source, frame, 0, 0);
            RotateInPlace_61fdc0(&vector, frame);
        }
    }
    ScaleAndPublish(body, vector);
}

void RestoreBase(void* payload) {
    // Own handler878B68 -> info8DBBF8 -> state0/-1 action878B60.
    // Its only action is the accepted base-table store61FEF0, once on either
    // normal completion or unwind; the runtime cleanup bridge owns that credit.
    QueuedEvent::ResetBaseStorage(static_cast<Retirement*>(payload)->self);
}
} // namespace

void NFS_THISCALL E911CallEvent::Release(E911CallEvent* self) {
    auto* const fields = static_cast<volatile E911CallEvent*>(self);
    fields->field_0 = NFS_AT(rdata_008A6708,
        __builtin_offsetof(::nfs::copy::Rdata_008A6708, field_0C));
    void* const gate = fields->field_1c;
    Retirement retirement{self, gate};
    platform::RunWithRuntimeCleanup(ApplyBodyVector, RestoreBase, &retirement);
}
} // namespace nfs::message

NFS_BIND_CODE(0x00637930, nfs::message::E911CallEvent::Release);
NFS_DIAGNOSTIC_CODE(0x00637930, nfs::message::E911CallEvent::Release);
