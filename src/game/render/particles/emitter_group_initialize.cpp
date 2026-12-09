#include "game/attrib/database/database.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using TimerReadFn = int();
}

// ---------------------------------------------------------------------------
// 0x0050C650 -- build the node, put it on the registry at 0x009166C0 and give
// it an identity frame.
//
// thiscall, two stack arguments, `ret 8`; the answer is `this`.
//
// The ring at +0x08 is closed on itself first. +0x70 takes whatever the
// registry answers for the first argument. +0x18 is the flag word, and it
// comes in as the second argument with bit 4 already set.
//
// +0x20 through +0x5C is a four-by-four frame written out flat, ones on the
// diagonal at +0x20, +0x34, +0x48 and +0x5C and zeros everywhere else. It is
// written out rather than looped because at -O3 a loop of stores becomes
// memset and the original makes no call there. +0x68 is a scale of its own and
// starts at one as well; +0x1C is sixteen bits wide and only two bytes of it
// are cleared.
//
// The time at +0x78 is Timer_Read's, and the last step -- asking 0x0050C260
// whether the flags are acceptable and moving bit 3 accordingly -- is skipped
// entirely when the first argument is zero.
//
// The SEH frame is unwind bookkeeping and is not reproduced; the module is
// built `-fno-exceptions`.
EmitterGroup* EmitterGroup::Initialize(int kind, int flags) {
    void* const self = this;
    // Keep the original fixed-field stores on their side of each callback.
    auto* const group = static_cast<volatile ::nfs::render::EmitterGroup*>(self);
    void* const ring = static_cast<unsigned char*>(self) + 0x08;
    group->field_8 = static_cast<unsigned char*>(ring);
    group->field_c = ring;

    group->field_70 = EmitterSystem::Current().GetOrCreateGroupData(
        static_cast<unsigned>(kind));

    group->field_1c = 0;
    group->field_68 = 1.0f;
    group->field_18 = static_cast<unsigned>(flags) | 0x10u;

    group->field_20 = 1.0f;
    group->field_24 = 0.0f;
    group->field_28 = 0.0f;
    group->field_2c = 0.0f;
    group->field_30 = 0.0f;
    group->field_34 = 1.0f;
    group->field_38 = 0.0f;
    group->field_3c = 0.0f;
    group->field_40 = 0.0f;
    group->field_44 = 0.0f;
    group->field_48 = 1.0f;
    group->field_4c = 0.0f;
    group->field_50 = 0.0f;
    group->field_54 = 0.0f;
    group->field_58 = 0.0f;
    group->field_5c = 1.0f;
    group->field_60 = 0u;

    group->field_6c = 0u;
    group->field_74 = 0;

    group->field_78 = ::nfs::CodeAt<TimerReadFn>(0x0045ce40u)();
    group->field_7c = 0;

    if (kind != 0) {
        if (CreateEmitters()) {
            group->field_18 |= 0x8u;
        } else {
            group->field_18 &= ~0x8u;
        }
    }

    return this;
}


// 0x0050C730, 117 bytes. Binds an emitter group to its attribute
// collection: refuses (0) when flag 0x8 of +0x18 is already set;
// otherwise sets flags 0x12, empties the list at +0x8 and the count at
// +0x1C, finds the collection (class 0xABA86E60, key +0x10; none answers
// 0), stores its system group at +0x70, and records whether SetEmitters
// succeeded as flag 0x8, which it also answers. Thiscall, bare `ret`.
bool EmitterGroup::BindCollection() {
    void* const self = this;
    auto* const group = static_cast<::nfs::render::EmitterGroup*>(self);
    unsigned flags = group->field_18;
    if (((flags >> 3) & 1u) != 0) {
        return false;
    }
    group->field_18 = flags | 0x12u;
    unsigned char* const list = static_cast<unsigned char*>(self) + 8;
    group->field_8 = list;
    group->field_c = list;
    group->field_1c = 0;
    void* const collection = ::nfs::attrib::Database::FindCollection(0xaba86e60u, At<unsigned>(self, 0x10u));
    if (collection == nullptr) {
        return false;
    }
    group->field_70 = EmitterSystem::Current().GetOrCreateGroupData(
        reinterpret_cast<unsigned>(collection));
    const bool set =
        CreateEmitters();
    flags = group->field_18;
    flags = set ? (flags | 8u) : (flags & ~8u);
    group->field_18 = flags;
    return ((flags >> 3) & 1u) != 0;
}

}  // namespace nfs::render

namespace nfs::attrib {
void* NFS_THISCALL ConstructNode_50c650(void* self, int kind, int flags) {
    return static_cast<::nfs::render::EmitterGroup*>(self)->Initialize(kind, flags);
}
bool NFS_THISCALL Bind_50c730(void* self) {
    return static_cast<::nfs::render::EmitterGroup*>(self)->BindCollection();
}
}

NFS_BIND_CODE(0x0050c650, nfs::attrib::ConstructNode_50c650);
NFS_DIAGNOSTIC_CODE(0x0050c650, nfs::attrib::ConstructNode_50c650);
NFS_BIND_CODE(0x0050c730, nfs::attrib::Bind_50c730);
NFS_DIAGNOSTIC_CODE(0x0050c730, nfs::attrib::Bind_50c730);
