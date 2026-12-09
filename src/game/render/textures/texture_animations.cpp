#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/render/geometry/render_pools.h"
#include "game/file/archives/key_presence_table.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/opaque.h"
#include "game/memory/pools/slotpool.h"
#include "game/render/textures/texture_animations.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct __attribute__((may_alias)) TextureAnimationStorage {
    unsigned char unk_00[0x18];
    unsigned volatile textureWord;
};
static_assert(offsetof(TextureAnimationStorage, textureWord) == 0x18);

struct __attribute__((may_alias)) TextureAnimationBindingTable {
    unsigned char unk_00[0x74];
    void* volatile records;
};
struct __attribute__((may_alias)) TextureAnimationTextureRegistry {
    unsigned char unk_00[0x14];
    TextureAnimationBindingTable* volatile table;
    int volatile recordCount;
};
static_assert(offsetof(TextureAnimationBindingTable, records) == 0x74);
static_assert(offsetof(TextureAnimationTextureRegistry, table) == 0x14);
static_assert(offsetof(TextureAnimationTextureRegistry, recordCount) == 0x18);

namespace {
struct __attribute__((may_alias)) AnimationTextureBinding {
    unsigned key;
    TextureAnimationTarget* volatile target;
};
struct __attribute__((may_alias)) AnimationTextureReadiness {
    unsigned char unk_00[0x3c];
    void* volatile secondaryRequired;
    unsigned char unk_40[0x30];
    void* volatile primaryData;
    void* volatile secondaryData;
};
static_assert(sizeof(AnimationTextureBinding) == 8);
static_assert(offsetof(AnimationTextureBinding, target) == 4);
static_assert(offsetof(AnimationTextureReadiness, secondaryRequired) == 0x3c);
static_assert(offsetof(AnimationTextureReadiness, primaryData) == 0x70);
static_assert(offsetof(AnimationTextureReadiness, secondaryData) == 0x74);

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
// The registry pointer is already held when the presence byte is tested.
// Only dereferencing it waits for that gate (0x00503037..0x0050304A).
TextureAnimationTarget* ResolveAnimationTarget(
    TextureAnimationTextureRegistry* textures, unsigned key) {
    if (file::KeyPresenceTable::ReadGlobalBucketVolatile(key) == 0u)
        return nullptr;
    TextureAnimationBindingTable* const table = textures->table;
    if (table == nullptr) return nullptr;
    void* const records = table->records;
    if (records == nullptr) return nullptr;
    const int count = textures->recordCount;
    auto* const binding = static_cast<AnimationTextureBinding*>(
        file::SortedRecordTable::FindFirst(
            key, records, count, 0u, sizeof(AnimationTextureBinding)));
    if (binding == nullptr) return nullptr;
    TextureAnimationTarget* const target = binding->target;
    if (target == nullptr) return nullptr;
    auto* const ready = reinterpret_cast<AnimationTextureReadiness*>(target);
    if (ready->primaryData == nullptr) return nullptr;
    if (ready->secondaryRequired != nullptr && ready->secondaryData == nullptr)
        return nullptr;
    return target;
}

using PoolFreeFn = void(void*, void*);

TextureAnimationPackState* LoadedAnimationPacks() {
    alignas(16) static constinit TextureAnimationPackState head{};
    return &head;
}

void NFS_THISCALL DestroyAnimationPack(void* node) {
    TextureAnimations::DestroyPack(*static_cast<TextureAnimationPackState*>(node));
}

void NFS_THISCALL ReleaseAnimationPackRing(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyAnimationPack,
        OpaqueAt<memory::ObjPool*>(::nfs::render::kTexturePackPool.Address()));
}

void ReleaseLoadedAnimationPacks() {
    ReleaseAnimationPackRing(reinterpret_cast<containers::RingLinks*>(LoadedAnimationPacks()));
}

int InitializeLoadedAnimationPacks() {
    TextureAnimationPackState* const head = LoadedAnimationPacks();
    head->next = head;
    head->previous = head;
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedAnimationPacks);
}
}  // namespace

TextureAnimationPackState* NFS_THISCALL TextureAnimations::ConstructPack(
        TextureAnimationPackState* pack, TextureAnimationTextureRegistry* textures,
        TextureAnimationRecord* records, TextureAnimationFrame* frames,
        int recordCount, unsigned frameCount) {
    pack->textures = textures;
    pack->records = records;
    pack->frames = frames;
    pack->recordCount = recordCount;
    pack->frameCount = frameCount;

    // The caller lends the raw chunk. Reload the record base after every
    // frame pointer write, as the native constructor does (0x00502F40).
    unsigned frameAddress = reinterpret_cast<unsigned>(frames);
    unsigned recordOffset = 0;
    for (int left = recordCount; left > 0; --left) {
        auto* const record = reinterpret_cast<TextureAnimationRecord*>(
            reinterpret_cast<unsigned>(pack->records) + recordOffset);
        record->frames = reinterpret_cast<TextureAnimationFrame*>(frameAddress);
        frameAddress += static_cast<unsigned>(record->frameCount) *
            sizeof(TextureAnimationFrame);
        recordOffset += sizeof(TextureAnimationRecord);
    }

    TextureAnimationPackState* const head = LoadedAnimationPacks();
    TextureAnimationPackState* const tail = head->previous;
    tail->next = pack;
    head->previous = pack;
    pack->previous = tail;
    pack->next = head;
    return pack;
}

void TextureAnimations::InitializeRecord(TextureAnimationPackState& pack,
                                         TextureAnimationRecord& record) {
    const int count = record.frameCount;
    TextureAnimationFrame* frame = record.frames;
    unsigned complete = 1;
    for (int left = count; left > 0; --left, ++frame) {
        const unsigned key = frame->key;
        TextureAnimationTextureRegistry* const textures = pack.textures;
        TextureAnimationTarget* const target = ResolveAnimationTarget(textures, key);
        if (target != nullptr) {
            frame->target = target;
            frame->data = CreateData(*target);
        } else {
            frame->target = nullptr;
            frame->data = nullptr;
            complete = 0;
        }
    }
    record.playing = complete;
    record.shownFrame = 0;
}

// 0x00502FF0: both table bounds are held across all animation allocations.
void TextureAnimations::InitializePack(TextureAnimationPackState* pack) {
    TextureAnimationRecord* record = pack->records;
    const int count = pack->recordCount;
    for (int left = count; left > 0; --left, ++record)
        InitializeRecord(*pack, *record);
}

// 0x00503200: the first matching record in ring order wins.
TextureAnimationRecord* TextureAnimations::FindRecordByKey(unsigned key) {
    auto* const head = LoadedAnimationPacks();
    TextureAnimationPackState* pack = head->next;
    while (pack != head) {
        const int count = pack->recordCount;
        TextureAnimationRecord* record = pack->records;
        for (int left = count; left > 0; --left, ++record) {
            if (record->key == key) return record;
        }
        pack = pack->next;
    }
    return nullptr;
}

// 0x006BEDE0: the storage is held across allocation; its word is read afterwards.
TextureAnimationData* TextureAnimations::CreateData(TextureAnimationTarget& target) {
    void* const pool = Global<void*>(NFS_AT(bss_00982ADC));
    TextureAnimationStorage* const storage = target.storage;
    auto* const data = static_cast<TextureAnimationData*>(reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate());
    data->textureWord = storage->textureWord;
    return data;
}

void TextureAnimations::ReleaseData(TextureAnimationData* data) {
    void* const pool = Global<void*>(NFS_AT(bss_00982ADC));
    CodeAt<PoolFreeFn>(0x00463ca0u)(pool, data);
}

// 0x006BEE20: a disabled animation must not read either supplied object.
void TextureAnimations::SetData(TextureAnimationTarget* target,
                                const TextureAnimationData* data) {
    if (Global<unsigned>(NFS_AT(data_009017E8)) == 0) return;
    TextureAnimationStorage* const storage = target->storage;
    const unsigned word = data->textureWord;
    storage->textureWord = word;
}

void TextureAnimations::UpdateRecord(TextureAnimationRecord& record,
                                     const volatile float& gameClock,
                                     const volatile float& realClock) {
    if (record.playing == 0) return;
    const int clockKind = record.clock;
    const float clock = clockKind == 1 ? realClock : gameClock;
    const int steps = record.stepCount;
    const int count = record.frameCount;
    const int stepped = math::IntegerConversion::ToInt32(
        static_cast<long double>(steps) * clock);
    // Native signed division precedes the positive-count loop guard.
    const int shown = stepped % count;
    if (shown == record.shownFrame) return;
    TextureAnimationFrame* const frames = record.frames;
    record.shownFrame = shown;
    for (int i = 0; i < count; ++i) {
        const unsigned wrapped = static_cast<unsigned>(shown) + static_cast<unsigned>(i);
        const int selected = static_cast<int>(wrapped) % count;
        const TextureAnimationData* const data = frames[selected].data;
        TextureAnimationTarget* const target = frames[i].target;
        SetData(target, data);
    }
}

// 0x005030D0: each clock is rounded once to binary32; products remain extended
// until IntegerConversion applies the game's rounding contract.
void TextureAnimations::Update() {
    if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) != 3 &&
        Global<float>(NFS_AT(bss_00925970)) ==
            Global<float>(NFS_AT(sharedFloatZero))) return;

    const int gameTicks = Global<int>(NFS_AT(data_008F8310));
    auto* const head = LoadedAnimationPacks();
    TextureAnimationPackState* pack = head->next;
    const volatile float gameClock = static_cast<long double>(gameTicks) *
        Global<float>(NFS_AT(sharedFloatOneSixtieth));
    const volatile float realClock =
        static_cast<long double>(Global<int>(NFS_AT(realTimeTicks))) *
        Global<float>(NFS_AT(sharedFloatOneSixtieth));
    while (pack != head) {
        const int count = pack->recordCount;
        TextureAnimationRecord* record = pack->records;
        for (int left = count; left > 0; --left, ++record)
            UpdateRecord(*record, gameClock, realClock);
        pack = pack->next;
    }
}

// 0x00502F80: frame bounds are held per record; pack bounds are fresh after frees.
void TextureAnimations::DestroyPack(TextureAnimationPackState& pack) {
    unsigned offset = 0;
    for (int index = 0; index < pack.recordCount; ++index, offset += 0x34u) {
        auto* const record = reinterpret_cast<TextureAnimationRecord*>(
            reinterpret_cast<unsigned char*>(pack.records) + offset);
        TextureAnimationFrame* frame = record->frames;
        for (int left = record->frameCount; left > 0; --left, ++frame) {
            if (frame->target != nullptr) ReleaseData(frame->data);
        }
    }
    TextureAnimationPackState* const next = pack.next;
    TextureAnimationPackState* const previous = pack.previous;
    previous->next = next;
    next->previous = previous;
}

void UpdateTextureAnimations() { TextureAnimations::Update(); }
void* NFS_THISCALL TextureInfoPlatInterface_CreateAnimData(void* self) {
    return TextureAnimations::CreateData(*static_cast<TextureAnimationTarget*>(self));
}
void NFS_STDCALL TextureInfoPlatInterface_ReleaseAnimData(void* data) {
    TextureAnimations::ReleaseData(static_cast<TextureAnimationData*>(data));
}
void NFS_THISCALL TextureInfoPlatInterface_SetAnimData(void* self, const void* data) {
    TextureAnimations::SetData(static_cast<TextureAnimationTarget*>(self),
                              static_cast<const TextureAnimationData*>(data));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x005030d0, nfs::render::UpdateTextureAnimations);
NFS_DIAGNOSTIC_CODE(0x005030d0, nfs::render::UpdateTextureAnimations);
NFS_BIND_CODE(0x006bede0, nfs::render::TextureInfoPlatInterface_CreateAnimData);
NFS_DIAGNOSTIC_CODE(0x006bede0, nfs::render::TextureInfoPlatInterface_CreateAnimData);
NFS_BIND_CODE(0x006bee00, nfs::render::TextureInfoPlatInterface_ReleaseAnimData);
NFS_DIAGNOSTIC_CODE(0x006bee00, nfs::render::TextureInfoPlatInterface_ReleaseAnimData);
NFS_BIND_CODE(0x006bee20, nfs::render::TextureInfoPlatInterface_SetAnimData);
NFS_DIAGNOSTIC_CODE(0x006bee20, nfs::render::TextureInfoPlatInterface_SetAnimData);

NFS_BIND_CODE(0x00502f80, nfs::render::DestroyAnimationPack);
NFS_DIAGNOSTIC_CODE(0x00502f80, nfs::render::DestroyAnimationPack);
NFS_BIND_CODE(0x00502f10, nfs::render::TextureAnimations::ConstructPack);
NFS_DIAGNOSTIC_CODE(0x00502f10, nfs::render::TextureAnimations::ConstructPack);
NFS_BIND_CODE(0x00506400, nfs::render::ReleaseAnimationPackRing);
NFS_DIAGNOSTIC_CODE(0x00506400, nfs::render::ReleaseAnimationPackRing);
NFS_BIND_CODE(0x00886260, nfs::render::InitializeLoadedAnimationPacks);
NFS_DIAGNOSTIC_CODE(0x00886260, nfs::render::InitializeLoadedAnimationPacks);
