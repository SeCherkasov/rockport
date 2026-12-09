#include "game/audio/banks/sound_load_record.h"
#include "core/original.h"
#include "game/containers/word_range.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}
namespace nfs::audio {
namespace {
unsigned WordSpan(const unsigned char* begin, const unsigned char* end) {
    const unsigned bytes = reinterpret_cast<unsigned>(end) -
                           reinterpret_cast<unsigned>(begin);
    return static_cast<unsigned>(__builtin_bit_cast(int, bytes) >> 2);
}

unsigned char* NextWord(unsigned char* pointer) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(pointer) + 4u);
}

template <auto reserve, auto insert>
void TransferWords(SoundLoadWords& destination, SoundLoadWords& source) {
    destination.Clear();
    auto* const from = static_cast<volatile SoundLoadWords*>(&source);
    auto* const into = static_cast<volatile SoundLoadWords*>(&destination);
    unsigned char* const begin = from->begin;
    const unsigned count = begin != nullptr ? WordSpan(begin, from->end) : 0u;
    (destination.*reserve)(count);

    for (unsigned char* word = from->begin; word != from->end; word = NextWord(word)) {
        unsigned char* const first = into->begin;
        const unsigned size = first != nullptr ? WordSpan(first, into->end) : 0u;
        if (first != nullptr && size < WordSpan(first, into->capacity)) {
            unsigned char* const end = into->end;
            containers::FillWords(reinterpret_cast<unsigned*>(end), 1,
                                  reinterpret_cast<const unsigned*>(word));
            into->end = NextWord(end);
        } else {
            unsigned char* const end = into->end;
            (destination.*insert)(end, 1, reinterpret_cast<const unsigned*>(word));
        }
    }
    source.Clear();
}
}  // namespace

AssetDescription* AssetDescription::Initialize() {
    auto* const fields = static_cast<volatile AssetDescription*>(this);
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    fields->keyLow = 0;
    fields->keyHigh = 0;
    fields->keyHash = 0;
    fields->name = empty;
    fields->state = -1;
    const unsigned long long wide = hash::Hash64String(empty);
    const unsigned narrow = HashString(empty);
    fields->keyLow = static_cast<unsigned>(wide);
    fields->keyHigh = static_cast<unsigned>(wide >> 32);
    fields->keyHash = narrow;
    fields->name = empty;
    fields->folder = 0;
    return this;
}

SoundLoadRequest* SoundLoadRequest::Initialize() {
    description.Initialize();
    auto* const fields = static_cast<volatile SoundLoadRequest*>(this);
    fields->asset = nullptr;
    fields->assetTag = 0;
    return this;
}

void SoundLoadRecord::Clear() {
    auto* const fields = static_cast<volatile SoundLoadRecord*>(this);
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    fields->description.state = -1;
    const unsigned long long wide = hash::Hash64String(empty);
    const unsigned narrow = HashString(empty);
    fields->description.keyHigh = static_cast<unsigned>(wide >> 32);
    fields->description.name = empty;
    fields->description.keyLow = static_cast<unsigned>(wide);
    fields->description.keyHash = narrow;
    fields->description.folder = 0;
    fields->storageKind = 0;
    fields->asset = nullptr;
    fields->dataWord = 0;
    fields->ownedDataWord = 0;
    fields->fileSize = 0;
    fields->descriptor = -1;
    fields->loaded = 0;
    fields->readComplete = 0;
    residentBlocks.Clear();
    unk_4c.Clear();
    fields->unk_5c = 0;
    fields->lastTouched = 0;
}

struct SoundLoadRecord::Lifetime {
    SoundLoadRecord* record;
    volatile int stage;
};

void SoundLoadRecord::ReleaseVector(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) {
        lifetime.record->unk_4c.Clear();
    } else if (stage == 0) {
        lifetime.record->residentBlocks.Clear();
    }
}

void SoundLoadRecord::UnwindVectors(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // Cleanup also continues the lower credits after an ordinary return.
        platform::RunWithRuntimeCleanup(ReleaseVector, UnwindVectors, payload);
    }
}

void SoundLoadRecord::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    SoundLoadRecord* const record = lifetime.record;
    auto* const fields = static_cast<volatile SoundLoadRecord*>(record);
    record->description.Initialize();
    record->residentBlocks.Initialize();
    lifetime.stage = 0;
    record->unk_4c.Initialize();
    fields->unk_5c = 0;
    lifetime.stage = 1;
    fields->lastTouched = 0;
    record->Clear();
    lifetime.stage = -1;
}

SoundLoadRecord* SoundLoadRecord::Construct() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindVectors, &lifetime);
    return this;
}

void SoundLoadRecord::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    SoundLoadRecord* const record = lifetime.record;
    auto* const fields = static_cast<volatile SoundLoadRecord*>(record);
    unsigned char* const second = fields->unk_4c.begin;
    lifetime.stage = 0;
    record->unk_4c.ClearCaptured(second);
    unsigned char* const first = fields->residentBlocks.begin;
    lifetime.stage = -1;
    record->residentBlocks.ClearCaptured(first);
}

void SoundLoadRecord::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindVectors, &lifetime);
}

SoundLoadRecord* SoundLoadRecord::TakeFrom(SoundLoadRecord* source) {
    auto* const from = static_cast<const volatile SoundLoadRecord*>(source);
    auto* const into = static_cast<volatile SoundLoadRecord*>(this);
    into->description.state = from->description.state;
    into->description.name = from->description.name;
    into->description.keyLow = from->description.keyLow;
    into->description.keyHigh = from->description.keyHigh;
    into->description.keyHash = from->description.keyHash;
    into->description.folder = from->description.folder;
    into->placement = from->placement;
    into->storageKind = from->storageKind;
    void* const asset = from->asset;
    into->asset = asset;
    if (asset != nullptr) {
        auto** const backlink = reinterpret_cast<void**>(
            static_cast<unsigned char*>(asset) + 0x20);
        if (*backlink == source) {
            *backlink = this;
        }
    }
    into->dataWord = from->dataWord;
    into->ownedDataWord = from->ownedDataWord;
    into->fileSize = from->fileSize;
    into->descriptor = from->descriptor;
    into->loaded = from->loaded;
    into->readComplete = from->readComplete;
    TransferWords<&SoundLoadWords::ReserveResidentBlocks,
                  &SoundLoadWords::InsertResidentBlocks>(
        residentBlocks, source->residentBlocks);
    TransferWords<&SoundLoadWords::ReserveUnk4c, &SoundLoadWords::InsertUnk4c>(
        unk_4c, source->unk_4c);
    into->unk_5c = from->unk_5c;
    into->lastTouched = from->lastTouched;
    return this;
}

}  // namespace nfs::audio
