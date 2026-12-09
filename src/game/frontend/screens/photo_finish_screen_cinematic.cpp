#include "game/audio/original_data/misc_sound_name.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/photofinishscreen.h"
#include "game/frontend/packages/fepackage.h"
#include "game/audio/nis/sound_channel_flags.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::message { void* NFS_THISCALL MMiscSound_MMiscSound(void*, unsigned); }
namespace nfs::frontend {
void FEManager_RequestPauseSimulation(unsigned);
void HideEverySingleHud_57d0f0();
void NFS_THISCALL Hermes_Message_Deliver(void*);
}

namespace nfs::frontend {
namespace {
bool Elapsed(volatile unsigned& difference) {
    unsigned short status;
    // FILD consumes the original argument cell as signed. No intermediate
    // rounding is introduced; C0 rejects both less and unordered.
    asm volatile("fildl %1\n\tfmuls %2\n\tfcomps %3\n\tfnstsw %%ax"
        : "=a"(status)
        : "m"(difference),
          "m"(*reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond))),
          "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatThreeQuarters)))
        : "st");
    return (status & 0x100u) == 0;
}
bool HasChild(const char* package, unsigned key, unsigned child) {
    return CodeAt<bool(const char*, unsigned, unsigned)>(0x00524a10u)(package, key, child);
}
void SelectChild(const char* package, unsigned key, unsigned child) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(package, key, child, 1);
}
}

void PhotoFinishScreen::AdvanceCinematic(volatile unsigned& cell) {
    auto* const fields = static_cast<volatile PhotoFinishScreen*>(this);
    const unsigned first = fields->cinematicStarted;
    const unsigned now = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWallClockTicks));
    if (first != 0 && first != 0x7fffffffu) {
        cell = now - first;
        if (Elapsed(cell)) { BeginCinematic(cell); return; }
    }
    const unsigned second = fields->summaryStarted;
    if (second == 0 || second == 0x7fffffffu) return;
    cell = now - second;
    if (Elapsed(cell)) SelectSummaryGroup(cell);
}

void PhotoFinishScreen::BeginCinematic(volatile unsigned& cell) {
    auto* const fields = static_cast<volatile PhotoFinishScreen*>(this);
    fields->cinematicStarted = 0;
    fields->summaryStarted = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWallClockTicks));
    HideEverySingleHud_57d0f0();
    const char* const package = fields->base.packageName;
    FEManager_RequestPauseSimulation(reinterpret_cast<unsigned>(package));
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(iceManagerStorage) + 0x78) = 1;
    const unsigned mode = fields->mode;
    if (mode == 1)
        PublishEvent(cell, Event::Cinematic, NFS_AT(rdata_008A2A04));
    else if (mode == 2)
        PublishEvent(cell, Event::Cinematic, NFS_AT(rdata_008A29F4));
    else
        PublishEvent(cell, Event::CinematicFromRace);
}

void PhotoFinishScreen::SelectSummaryGroup(volatile unsigned& cell) {
    auto* const fields = static_cast<volatile PhotoFinishScreen*>(this);
    const char* package = fields->base.packageName;
    fields->summaryStarted = 0;
    if (!HasChild(package, 0x47ff4e7cu, 0x0013c37bu))
        SelectChild(fields->base.packageName, 0x47ff4e7cu, 0x0013c37bu);
    if (fields->mode == 2) {
        if (!HasChild(fields->base.packageName, 0x857fb472u, 0x5079c8f8u))
            SelectChild(fields->base.packageName, 0x857fb472u, 0x5079c8f8u);
        package = fields->base.packageName;
        const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008A29E4)));
        SelectChild(package, key, 0x5079c8f8u);
        EmitNamed(NFS_AT(rdata_008A29D8));
        FinishCinematic(cell);
        return;
    }
    const char* group;
    const unsigned toll = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008A29C0)));
    if (fields->textureHash == toll) group = reinterpret_cast<const char*>(NFS_AT(rdata_008A2704));
    else {
        const unsigned rival = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008A1750)));
        group = reinterpret_cast<const char*>(fields->textureHash == rival
            ? NFS_AT(rdata_008A26F8) : NFS_AT(rdata_008A29B0));
    }
    package = fields->base.packageName;
    const unsigned key = str::Hash(group);
    SelectChild(package, key, 0x5079c8f8u);
    if (!HasChild(fields->base.packageName, 0x286a9cd4u, 0x5079c8f8u))
        SelectChild(fields->base.packageName, 0x286a9cd4u, 0x5079c8f8u);
    FinishCinematic(cell);
}

void PhotoFinishScreen::FinishCinematic(volatile unsigned& cell) {
    PublishSummary();
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(iceManagerStorage) + 0x78) = 0;
    const unsigned text = HashString(reinterpret_cast<const char*>(NFS_AT(miscSoundName)));
    unsigned char frame[0x20];
    void* const built = message::MMiscSound_MMiscSound(frame, 2);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(built) + 4) = text;
    Hermes_Message_Deliver(built);
    PublishEvent(cell, Event::Sound, 1);
    ::nfs::audio::SoundChannelFlags::Apply(
        0, 0xf, reinterpret_cast<const char*>(NFS_AT(rdata_008A1744)));
    ::nfs::audio::SoundChannelFlags::Apply(
        1, 1, reinterpret_cast<const char*>(NFS_AT(rdata_008A2A24)));
}
} // namespace nfs::frontend
