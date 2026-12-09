#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/original_data/owned_record_names.h"
#include "game/race/status/race_publication.h"
#include "game/math/transforms/identity_transform.h"
#include "game/race/placements/gameplay_trigger.h"
#include "game/attrib/collections/collection_handle.h"

#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
bool NFS_THISCALL IsDerivedFrom_5e28b0(void*, unsigned);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* NFS_THISCALL Get_1bb16f14(void*);
}
namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
void TurnRowsAboutSecondAxis(const void*, float, void*);
}

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

struct __attribute__((may_alias)) DepthValue {
    unsigned char unk_00[0xb0];
    unsigned char unk_b0;
};
struct __attribute__((may_alias)) DepthSource {
    unsigned char unk_00[0x10];
    DepthValue* unk_10;
};
static_assert(offsetof(DepthValue, unk_b0) == 0xb0);
static_assert(offsetof(DepthSource, unk_10) == 0x10);

inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

inline unsigned BitsOf(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

using GetValueFn = void* NFS_THISCALL(void* owner, unsigned key, int index);
using DefaultFn = void*(unsigned size);
using TurnFn = void(const void* source, float turns, void* result);
using TransformFn = void(const void* vector, const void* matrix, void* out);
using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
using SqrtFn = long double(float value);
using IsClassFn = bool NFS_THISCALL(void* self, unsigned key);
using GetByteFn = void* NFS_THISCALL(void* owner);
struct __attribute__((may_alias)) FlagWord { unsigned short value; };

void* AttributeOrDefault(void* owner, unsigned key, unsigned size) {
    void* value = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(owner, key, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(size);
    }
    return value;
}

// The sixteen immediate stores MSVC writes out, in its own order: the
// diagonal first and then the rest downward. A loop or an initialiser here
// becomes a call to memset, and the original makes no call.
void PutIdentity(unsigned* cells) {
    cells[0x00u / 4u] = 0x3f800000u;
    cells[0x14u / 4u] = 0x3f800000u;
    cells[0x28u / 4u] = 0x3f800000u;
    cells[0x3cu / 4u] = 0x3f800000u;
    cells[0x38u / 4u] = 0u;
    cells[0x34u / 4u] = 0u;
    cells[0x30u / 4u] = 0u;
    cells[0x2cu / 4u] = 0u;
    cells[0x24u / 4u] = 0u;
    cells[0x20u / 4u] = 0u;
    cells[0x1cu / 4u] = 0u;
    cells[0x18u / 4u] = 0u;
    cells[0x10u / 4u] = 0u;
    cells[0x0cu / 4u] = 0u;
    cells[0x08u / 4u] = 0u;
    cells[0x04u / 4u] = 0u;
}

}  // namespace

void GameplayTrigger::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GameplayTrigger* const trigger = lifetime.trigger;
    trigger->object.Initialize(lifetime.description, 5);
    lifetime.stage = 0;
    auto* const storage = static_cast<volatile GameplayTrigger*>(trigger);
    storage->object.vtable = NFS_AT(gameplayTriggerBaseTable);
    // Native 766810 zeroes only sixteen words of this 0x50-byte member.
    auto* const words = reinterpret_cast<volatile unsigned*>(&trigger->placement);
    for (unsigned index = 0; index < 16; ++index) {
        words[index] = 0;
    }
    storage->placement.unk_4c = 0;
    storage->references.first = nullptr;
    storage->references.last = nullptr;
    storage->references.end = nullptr;
    storage->icon = nullptr;
    storage->activationReferences = 0;
    storage->active = 0;
    storage->emitterGroups[0] = nullptr;
    storage->emitterGroups[1] = nullptr;
    lifetime.stage = 2;
    trigger->InitializePlacement();
    // Successful construction transfers the members to the trigger's lifetime.
    lifetime.stage = -1;
}

GameplayTrigger* GameplayTrigger::Initialize(const unsigned* description) {
    Lifetime lifetime{this, description, -1};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

void GameplayTrigger::InitializePlacement() {
    auto* const obj = static_cast<volatile GameplayTrigger*>(this);
    void* const handle = &object.attributes;

    unsigned firstTurn[16];
    ::nfs::CopyWords(firstTurn, ::nfs::math::IdentityTransform(),
                     0x10u);

    unsigned quad[4];
    quad[0] = 0u;
    quad[1] = 0u;
    quad[2] = 0x3f800000u;
    PutIdentity(firstTurn);

    {
        const void* const rotation =
            AttributeOrDefault(handle, 0x5a6a57c6u, 4u);
        volatile float turns = Wide(*static_cast<const float*>(rotation)) * NFS_OBJ(rdata_008A3874);
        ::nfs::Named<TurnFn>(&::nfs::math::TurnRowsAboutSecondAxis)(firstTurn, turns, firstTurn);
    }
    ::nfs::Named<TransformFn>(&::nfs::math::TransformVector_401670)(quad, firstTurn, quad);

    obj->placement.direction.x = quad[0];
    obj->placement.direction.y = quad[1];
    obj->placement.direction.z = quad[2];

    ::nfs::CodeAt<ReserveFn>(0x005f2090u)(
        &references, 8u);

    void* const position =
        ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(handle, 0x9f743a0eu, 0);
    void* const placed =
        position != nullptr ? position
                            : ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);

    unsigned triple[3] = {0u, 0u, 0u};
    bool haveTriple = false;
    if (void* const found =
            ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(handle, 0x6d9e21adu, 0)) {
        triple[0] = static_cast<const unsigned*>(found)[0];
        triple[1] = static_cast<const unsigned*>(found)[1];
        triple[2] = static_cast<const unsigned*>(found)[2];
        haveTriple = true;
    }

    unsigned axes[3];
    axes[2] = static_cast<const unsigned*>(placed)[0];
    unsigned negated;
    __asm__ volatile("flds %1\n\tfchs\n\tfstps %0" : "=m"(negated)
                     : "m"(static_cast<const float*>(placed)[1]) : "st", "memory");
    axes[0] = negated;
    axes[1] = static_cast<const unsigned*>(placed)[2];

    unsigned pack[4];
    unsigned secondTurn[16];
    ::nfs::CopyWords(secondTurn, ::nfs::math::IdentityTransform(),
                     0x10u);
    pack[0] = triple[1];
    pack[1] = triple[2];
    pack[2] = triple[0];
    quad[0] = triple[1];
    quad[1] = triple[2];
    quad[2] = triple[0];

    if (void* const radius =
            ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(handle, 0x39bf8002u, 0)) {
        quad[3] = *static_cast<const unsigned*>(radius);
        obj->placement.flags = (obj->placement.flags & 0xffffff3fu) |
                                    0x30u;
        const float given = AsFloat(quad[3]);
        volatile float doubledSlot = Wide(given) + given;
        const unsigned doubled = BitsOf(doubledSlot);
        quad[2] = doubled;
        quad[1] = doubled;
        quad[0] = doubled;
    } else if (haveTriple) {
        const long double alongFirst =
            Wide(AsFloat(quad[0])) * NFS_OBJ(sharedGeneralHalf);
        const long double alongSecond =
            Wide(AsFloat(quad[2])) * NFS_OBJ(sharedGeneralHalf);
        obj->placement.flags = (obj->placement.flags & 0xffffff1fu) |
                                    0x10u;
        volatile float squared = alongSecond * alongSecond + alongFirst * alongFirst;
        volatile float radius = ::nfs::Named<SqrtFn>(&::nfs::math::SquareRootRaw)(squared);
        quad[3] = BitsOf(radius);
    } else {
        const void* const width =
            AttributeOrDefault(handle, 0x5816c1fcu, 4u);
        quad[0] = *static_cast<const unsigned*>(width);
        const long double half =
            Wide(AsFloat(quad[0])) * NFS_OBJ(sharedGeneralHalf);
        obj->placement.flags = (obj->placement.flags & 0xffffff1fu) |
                                    0x10u;
        quad[1] = 0x42480000u;
        quad[2] = 0x3f800000u;
        volatile float squared = half * half + NFS_OBJ(sharedFloatQuarter);
        volatile float radius = ::nfs::Named<SqrtFn>(&::nfs::math::SquareRootRaw)(squared);
        quad[3] = BitsOf(radius);
    }

    PutIdentity(secondTurn);
    {
        const void* const rotation =
            AttributeOrDefault(handle, 0x5a6a57c6u, 4u);
        volatile float turns = Wide(*static_cast<const float*>(rotation)) * NFS_OBJ(rdata_008A3874);
        ::nfs::Named<TurnFn>(&::nfs::math::TurnRowsAboutSecondAxis)(secondTurn, turns, secondTurn);
    }

    {
        const float held = AsFloat(quad[1]);
        obj->placement.unk_00 = secondTurn[0x00u / 4u];
        volatile float doubled = Wide(held) + held;
        obj->placement.unk_14 = BitsOf(doubled);
        obj->placement.unk_04 = secondTurn[0x04u / 4u];
        obj->placement.unk_08 = secondTurn[0x08u / 4u];
        obj->placement.unk_0c = secondTurn[0x0cu / 4u];
        obj->placement.unk_0c = quad[0];
    }

    obj->placement.unk_20 = secondTurn[0x20u / 4u];
    obj->placement.unk_24 = secondTurn[0x24u / 4u];
    obj->placement.unk_28 = secondTurn[0x28u / 4u];
    obj->placement.unk_2c = secondTurn[0x2cu / 4u];

    pack[1] = axes[1];
    obj->placement.unk_2c = quad[2];
    pack[0] = axes[0];
    pack[2] = axes[2];
    pack[3] = quad[3];

    obj->placement.position.x = pack[0];
    obj->placement.position.y = pack[1];
    obj->placement.position.z = pack[2];
    obj->placement.unk_3c = pack[3];

    obj->placement.flags = (obj->placement.flags & 0xf0u) |
                                0x04810d01u;
    obj->placement.unk_1e = 0u;

    {
        const void* const once = AttributeOrDefault(handle, 0xce4261acu, 1u);
        if (*static_cast<const unsigned char*>(once) != 0) {
            obj->placement.flags |= 0x200u;
        }
    }

    void* const slot = &metadata;
    obj->metadata.unk_00 = 1u;
    obj->metadata.unk_10 = 0xc34649c0u;
    obj->metadata.unk_14 = 8u;
    obj->metadata.unk_18 = 0x10u;
    obj->metadata.collectionKey =
        ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
    obj->placement.metadata = slot;

    ConfigureIcon(static_cast<const unsigned*>(placed));
}

void GameplayTrigger::ConfigureIcon(const unsigned* placed) {
    auto* const obj = static_cast<volatile GameplayTrigger*>(this);
    void* const handle = &object.attributes;
    if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0xf05931abu)) {
        reinterpret_cast<volatile FlagWord*>(&object.flags)->value |= 0x200u;

        const void* const named = AttributeOrDefault(handle, 0x277566f3u, 4u);
        void* const entry = reinterpret_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindByCollectionKey(*static_cast<const unsigned*>(named));
        if (entry != nullptr) {
            unsigned kind = 0u;
            bool attach = true;
            if (static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->ReadFlag(0xff5ee5d6u, 5u)) != 0) {
                kind = 7u;
            } else {
                const int type = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->RaceType());
                // 0x00601D3C: anything above five leaves without attaching.
                if (static_cast<unsigned>(type) > 5u) {
                    attach = false;
                } else {
                    kind = static_cast<unsigned>(type) + 1u;
                }
            }
            if (attach) {
                obj->icon =
                    attrib::GameplayManager::Current()->CreateIcon(kind,
                        static_cast<const unsigned*>(placed), 0u, 0u);
            } else {
                return;
            }
        }
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x73049919u)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 0x20u;
        obj->icon = attrib::GameplayManager::Current()->CreateIcon(9u,
            static_cast<const unsigned*>(placed), 0u, 0u);
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x4698966bu)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 0x40u;
        obj->icon = attrib::GameplayManager::Current()->CreateIcon(0xau,
            static_cast<const unsigned*>(placed), 0u, 0u);
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x326427bbu)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 0x80u;
        obj->icon = attrib::GameplayManager::Current()->CreateIcon(8u,
            static_cast<const unsigned*>(placed), 0u, 0u);
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0xb05871d3u)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 1u;
        const void* const byte =
            ::nfs::Named<GetByteFn>(&::nfs::attrib::Get_1bb16f14)(handle);
        const unsigned kind =
            *static_cast<const unsigned char*>(byte) != 0 ? 0xdu : 0xeu;
        obj->icon = attrib::GameplayManager::Current()->CreateIcon(kind,
            static_cast<const unsigned*>(placed), 0u, 0u);
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x45e28759u)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 4u;
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x76720f56u)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 8u;
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0xa3e939e9u)) {
        static_cast<volatile GameplayObject*>(&object)->unk_19 |= 0x10u;
    } else if (::nfs::Named<IsClassFn>(&::nfs::attrib::IsDerivedFrom_5e28b0)(this, 0x98217dbfu)) {
        obj->icon = attrib::GameplayManager::Current()->CreateIcon(0xfu,
            static_cast<const unsigned*>(placed), 0u, 0u);
    }

    if (obj->icon == nullptr) {
        return;
    }

    const void* const limit = AttributeOrDefault(handle, 0x6ce23062u, 4u);
    if (*static_cast<const int*>(limit) <= 0) {
        return;
    }

    const unsigned char depth = static_cast<DepthSource*>(
        NFS_OBJ(bss_0091CF90, .field_00))->unk_10->unk_b0;
    const void* const again = AttributeOrDefault(handle, 0x6ce23062u, 4u);
    if (static_cast<int>(depth) > *static_cast<const int*>(again)) {
        return;
    }

    reinterpret_cast<volatile unsigned char*>(obj->icon)[2] |= 1u;
    reinterpret_cast<volatile unsigned char*>(obj->icon)[2] |= 2u;
    return;
}

}  // namespace nfs::race
