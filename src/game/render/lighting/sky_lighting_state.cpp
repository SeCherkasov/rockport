#include "game/render/lighting/sky_lighting_state.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/scene/scene_view.h"
#include "game/runtime/flow/manager.h"
#include "game/attrib/original_data/objects.h"

#include <cstring>

namespace nfs::attrib {
void* NFS_THISCALL ConstructTuning_770d70(void* self);
}

namespace nfs::render {
static_assert(sizeof(SkyLightingState*) == 4);

namespace detail {
constinit SkyLightingState* publishedSkyLightingState = nullptr;
}  // namespace detail

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct TrackedWord {
    const void* owner = nullptr;
    unsigned previous = 0, written = 0;
    bool pending = false;
};
constexpr unsigned skyOffsets[] = {0, 8, 0x0c, 0x10};
TrackedWord skyInputs[4], weatherInputs[2], overcastInput;

unsigned ReadWord(const void* owner, unsigned offset) {
    unsigned word;
    std::memcpy(&word, static_cast<const unsigned char*>(owner) + offset, sizeof word);
    return word;
}
void WriteWord(TrackedWord& saved, void* owner, unsigned offset, unsigned word) {
    const unsigned current = ReadWord(owner, offset);
    // Rebase if gameplay changed the cell since our last write. Never undo
    // time progression or a later unrelated scripted weather update.
    if (!saved.pending || saved.owner != owner || current != saved.written)
        saved.previous = current;
    saved.owner = owner;
    saved.written = word;
    saved.pending = true;
    std::memcpy(static_cast<unsigned char*>(owner) + offset, &word, sizeof word);
}
void RestoreWord(TrackedWord& saved, void* currentOwner, unsigned offset) {
    // Compare current identity first: a retired sky/weather pointer is never read.
    if (saved.pending && currentOwner && saved.owner == currentOwner &&
        ReadWord(currentOwner, offset) == saved.written)
        std::memcpy(static_cast<unsigned char*>(currentOwner) + offset,
                    &saved.previous, sizeof saved.previous);
    saved = {};
}
void* Overcast() { return &NFS_OBJ(data_00905CE8); }
}

SkyLightingState* InitializeSkyLightingState() {
    using Constructor = void* NFS_THISCALL(void*);
    constexpr unsigned kStateSize = 0x190u;
    void* const block = memory::runtime::Allocate(kStateSize);
    void* const built = block == nullptr ? nullptr :
        Named<Constructor>(&attrib::ConstructTuning_770d70)(block);
    auto* const state = static_cast<SkyLightingState*>(built);
    // Also invalidate a reused allocation address: pointer equality alone
    // cannot distinguish the new sky object's lifetime from the previous one.
    for (auto& saved : skyInputs) saved = {};
    detail::SkyLightingStateSlot() = state;
    return state;
}

void ApplyXbox360NisTimeOfDay(const void* source) {
    if (xbox360_environment::ActiveGraphicsProfile() != GraphicsProfile::Xbox360) return;
    void* const sky = CurrentSkyLightingState();
    if (!sky) return;
    // ASI1003c570..1003c5ad, installed at0062ecb0 by10039bcb.
    const unsigned words[] = {ReadWord(source, 8), ReadWord(source, 4),
                              ReadWord(source, 0x0c), ReadWord(source, 0x10)};
    WriteWord(skyInputs[0], sky, 0, words[0]);
    WriteWord(skyInputs[1], sky, 8, words[1]);
    WriteWord(skyInputs[2], sky, 0x0c, words[2]);
    WriteWord(overcastInput, Overcast(), 0, words[3]);
}

void RestoreXbox360NisInputs() {
    for (unsigned i = 0; i != 4; ++i)
        RestoreWord(skyInputs[i], CurrentSkyLightingState(), skyOffsets[i]);
    for (unsigned i = 0; i != 2; ++i)
        RestoreWord(weatherInputs[i], SceneViewRegistry::Get(i + 1)->unknown68, 0x290);
    RestoreWord(overcastInput, Overcast(), 0);
}

void ApplyXbox360NisWeather() {
    if (xbox360_environment::ActiveGraphicsProfile() != GraphicsProfile::Xbox360 ||
        game::GameFlowManager::Current().State() != 3) return;
    // X360Stuff 4.2 Update 0x10034AFC..0x10034B65, default
    // ResetOvercastOverrideAfterNIS=1. Preserve the exact state test: the
    // override is consumed into both player records before it is cleared.
    const float overcast = NFS_OBJ(data_00905CE8).field_00;
    if (overcast >= 0.0f) {
        const unsigned word = ReadWord(Overcast(), 0);
        for (unsigned index = 1; index <= 2; ++index) {
            void* const record = SceneViewRegistry::Get(index)->unknown68;
            if (record != nullptr)
                WriteWord(weatherInputs[index - 1], record, 0x290, word);
        }
        WriteWord(overcastInput, Overcast(), 0, 0xbf800000u);
    }
    void* const sky = CurrentSkyLightingState();
    if (sky == nullptr) return;
    WriteWord(skyInputs[0], sky, 0, 0x3f800000u);
    WriteWord(skyInputs[2], sky, 0x0c, 0x4051eb85u);
    WriteWord(skyInputs[3], sky, 0x10, 0x3f000000u);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bf290, nfs::render::InitializeSkyLightingState);
NFS_DIAGNOSTIC_CODE(0x006bf290, nfs::render::InitializeSkyLightingState);
