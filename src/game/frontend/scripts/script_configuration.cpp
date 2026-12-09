#include "game/frontend/scripts/fescript.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));

volatile Word& TrackWord(void* tracks, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(tracks) + offset);
}

volatile unsigned char& TrackByte(void* tracks, unsigned offset) {
    return *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(tracks) + offset);
}
}  // namespace

void FEScript::ReleaseName() {
    auto* script = static_cast<volatile FEScript*>(this);
    char* const previous = script->name;
    if (previous != nullptr) {
        memory::runtime::Release(previous);
        script->name = nullptr;
    }
}

void FEScript::CopyName(const char* source) {
    unsigned length = 0;
    const auto* input = reinterpret_cast<const volatile unsigned char*>(source);
    while (input[length] != 0) {
        ++length;
    }
    auto* const copy = static_cast<unsigned char*>(
        memory::runtime::Allocate(length + 1u));
    auto* script = static_cast<volatile FEScript*>(this);
    script->name = reinterpret_cast<char*>(copy);

    unsigned offset = 0;
    unsigned char character;
    do {
        character = input[offset];
        static_cast<volatile unsigned char*>(copy)[offset] = character;
        ++offset;
    } while (character != 0);
    script->nameHash = str::HashUpperUnsigned(script->name);
}

void FEScript::SetNameBorrowed(const char* volatile& incoming) {
    ReleaseName();
    // Native 5B282B reads the original name word after releasing the old name.
    const char* const source = incoming;
    static_cast<volatile FEScript*>(this)->nameHash = ~0u;
    if (source != nullptr) {
        CopyName(source);
    }
}

void NFS_THISCALL FEScript::SetRepeatMode(FEScript* self, unsigned char mode) {
    auto* script = static_cast<volatile FEScript*>(self);
    const unsigned previous = script->repeatMode;
    // Native snapshots count before publishing the script's repeat mode.
    const unsigned initialCount = script->trackCount;
    script->repeatMode = (previous & ~3u) | static_cast<unsigned>(mode);
    if (initialCount == 0) {
        return;
    }
    unsigned index = 0;
    unsigned offset = 0;
    for (;;) {
        TrackByte(script->tracks, offset + 3u) = mode;
        const unsigned count = script->trackCount;
        ++index;
        offset += 0x38u;
        if (index >= count) {
            return;
        }
    }
}

void NFS_THISCALL FEScript::SetTrackDuration(FEScript* self, unsigned duration) {
    auto* script = static_cast<volatile FEScript*>(self);
    const unsigned initialCount = script->trackCount;
    script->field_c = duration;
    if (initialCount == 0) {
        return;
    }
    const unsigned low = duration & 0x00ffffffu;
    unsigned index = 0;
    unsigned offset = 0;
    for (;;) {
        volatile Word& packed = TrackWord(script->tracks, offset + 4u);
        packed = (packed & 0xff000000u) | low;
        const unsigned count = script->trackCount;
        ++index;
        offset += 0x38u;
        if (index >= count) {
            return;
        }
    }
}

FEKeyTrack* NFS_THISCALL FEScript::FindTrackByOutput(FEScript* self, unsigned index) {
    auto* script = static_cast<volatile FEScript*>(self);
    const unsigned count = script->trackCount;
    const auto* outputs = reinterpret_cast<const volatile int*>(
        NFS_AT(rdata_008A2BE8));
    const int wanted = outputs[index];
    if (count == 0) {
        return nullptr;
    }
    void* const block = script->tracks;
    unsigned position = 0;
    unsigned offset = 0;
    do {
        const int output = static_cast<signed char>(TrackByte(block, offset + 7u));
        if (output == wanted) {
            return reinterpret_cast<FEKeyTrack*>(
                reinterpret_cast<unsigned>(block) + position * 0x38u);
        }
        ++position;
        offset += 0x38u;
    } while (position < count);
    return nullptr;
}
}  // namespace nfs::frontend
