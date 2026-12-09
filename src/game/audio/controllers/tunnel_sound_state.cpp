#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/controllers/tunnel_sound_detail.h"
#include "game/world/roads/trackpathmanager.h"
#include "core/opaque.h"
namespace nfs { unsigned HashString(const char*); }
namespace nfs::message { void* NFS_THISCALL MMiscSound_MMiscSound(void*, unsigned); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*);
void NFS_THISCALL CaptureData_74b640(void*, unsigned, unsigned);
void* NFS_THISCALL PointerAt_73d810(void*, int);
}
namespace nfs::audio {
long double GainFromHundredthsDb_4e4270(int);
void* NFS_THISCALL FindByField10_4d9680(void*, void*);
}

namespace nfs::audio::tunneldetail {
constinit const TunnelReverbPresets kTunnelReverbPresets = {
    {-300, 0, -300, 0, 120, 120},
    {-300, 0, -300, 0, 120, 120},
    {-300, 0, -300, 0, 120, 120},
    {-300, 0, -300, 0, 120, 120},
    {-300, 0, -300, 0, 120, 120},
    {0, -200, 0, -200, 300, 120},
    {0, -200, 0, -200, 120, 120},
    {-900, 0, -900, 0, 120, 120},
    {-1200, 0, -1200, 0, 120, 120},
    {-900, 0, -900, 0, 120, 120},
    {-900, 0, -900, 0, 120, 120},
    {-300, 0, -300, 0, 120, 120},
};
}  // namespace nfs::audio::tunneldetail

namespace nfs::audio {
using namespace tunneldetail;
namespace {
void AnnounceTunnel_4c5c00(unsigned payload) {

    const unsigned name = ::nfs::HashString(
        reinterpret_cast<const char*>(NFS_AT(rdata_008974E4)));

    unsigned char frame[0x14];
    void* const event = ::nfs::message::MMiscSound_MMiscSound(frame, payload);
    At<unsigned>(event, 4) = name;
    ::nfs::frontend::Hermes_Message_Deliver(event);
}

}
void TunnelSoundController::RefreshSource() {

    void* const owner = base.owner;
    inTunnel = 0;
    publishedInTunnel = 0;
    void* const block = At<void*>(owner, 0x34);
    if (At<int>(block, 0x228) == 0 && At<int>(owner, 0x10) == 0) {
        announceTransition = 1;
    } else {
        announceTransition = 0;
    }
    occluded = 0;
}
void* TunnelSoundController::FindTunnel(const float* key, int row) {

    void* const list = &::nfs::world::TrackPathManager::Get();

    void* entry = ::nfs::world::TrackPathManager_FindZone(list, key, row, nullptr);
    while (entry != nullptr) {
        if (At<float>(entry, 0x14) == Constant(NFS_AT(sharedFloatZero))) {
            return entry;
        }
        void* const block = At<void*>(base.owner, 0x34);
        if (At<float>(entry, 0x14) >= At<float>(block, 0x48)) {
            return entry;
        }
        entry = ::nfs::world::TrackPathManager_FindZone(list, key, row, entry);
    }
    return nullptr;
}
void TunnelSoundController::PublishMixerOutputs() {

    base.output[0] = 0;
    base.output[1] = 0;
    base.output[2] = 0;
    base.output[3] = 0;
    base.output[4] = (occluded != 0) ? 0x7fff : 0;

    void* const block = At<void*>(base.owner, 0x34);
    if (At<int>(block, 0x228) == 0) {
        base.output[5] = scaledLevels[3];
        base.output[6] = scaledLevels[2];
    }

    if (inTunnel == 0) {
        return;
    }
    const int state = tunnelKind;
    if (state >= 4 && state <= 5) {
        base.output[1] = 0x7fff;
    } else if (state == 7) {
        base.output[2] = 0x7fff;
    } else {
        base.output[0] = 0x7fff;
    }
    base.output[3] = 0x7fff;
}
void TunnelSoundController::SetReverbShift(int shift) {

    if (transitionRequested != 0) {
        return;
    }
    if (transitionPending != 0) {
        return;
    }

    const unsigned index = reverbType;
    reverbShift = static_cast<float>(shift);

    const auto& row = ReverbPreset(index);

    int first = row.firstLevel + shift;
    if (first <= -10000) {
        first = -10000;
    } else if (first > 0) {
        first = 0;
    }

    int second = row.secondLevel + shift;
    if (second <= -10000) {
        second = -10000;
    } else if (second > 0) {
        second = 0;
    }

    targetLevels[0] = static_cast<float>(GainFromHundredthsDb_4e4270(first));
    targetLevels[1] = static_cast<float>(GainFromHundredthsDb_4e4270(second));
}
void TunnelSoundController::RequestReverb(unsigned handle, int shift) {

    requestedReverbType = handle;
    reverbShift = static_cast<float>(shift);
    transitionRequested = 1;

    const unsigned index = reverbType;
    const int duration = ReverbPreset(index).requestDuration;
    const float rate =
        static_cast<float>(static_cast<long double>(duration) *
                           static_cast<long double>(Constant(NFS_AT(earlySharedFloat0p001))));
    transition.duration = rate;
    if (rate <= Constant(NFS_AT(sharedFloatZero))) {
        StoreBits(transition.duration, 0x3c23d70au);
    }

    transition.to = 1.0f;
    transition.from = 0;
    transition.shape = 0;
    transition.complete = 0;
    transition.value = 0;
    transition.elapsed = 0;
    targetLevels[0] = 0;
    targetLevels[1] = 0;
    targetLevels[2] = 1.0f;
    targetLevels[3] = 1.0f;
}

// 0x004bea70: preserve both accessor reads and their full returned words.
void TunnelSoundController::UpdateReverb() {

    previousReverbIndex = reverbIndex;
    unsigned kept = 0;
    if (Global<void*>(NFS_AT(bss_00914A84, __builtin_offsetof(::nfs::copy::Bss_00914A84, field_0C))) != nullptr) {
        void* const car = base.car;
        if (car != nullptr && sourceKind == 2) {
            void* const record = At<void*>(car, 0x34);
            if (record != nullptr) {
                void* const accessor = reinterpret_cast<void*>(NFS_AT(bss_00914A84));
                ::nfs::world::CaptureData_74b640(
                    accessor, At<unsigned>(record, 0x40),
                    At<unsigned>(record, 0x44));
                reverbIndex =
                    reinterpret_cast<unsigned>(::nfs::world::PointerAt_73d810(accessor,
                                                                   0));
                kept = reinterpret_cast<unsigned>(::nfs::world::PointerAt_73d810(accessor, 2));
            }
        }
    }
    const int current = reverbIndex;
    if (current >= 12 || current < 0) {
        reverbIndex =
            At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x70) != 1 ? 9 : 0;
    }
    // Opaque: GCC would otherwise fold the index 9 into 0x008EFCB4.
    const int index = ::nfs::Opaque(reverbIndex);
    int type = reinterpret_cast<const int*>(NFS_AT(data_008EFC90))[index];
    if (type >= 12) {
        type = 9;
    }
    if (index != previousReverbIndex && inTunnel == 0) {
        RequestReverb(type, static_cast<int>(kept));
        return;
    }
    SetReverbShift(static_cast<int>(kept));
}

// 0x004c5c00: probe order and announcements remain observable.
void TunnelSoundController::UpdateTunnelState() {

    tunnelKind = 3;
    bool blocked = FindTunnel(reinterpret_cast<const float*>(At<unsigned char*>(base.owner, 0x34) + 0x40), 3) != nullptr;

    if (!blocked) {
        tunnelKind = 4;
        blocked = FindTunnel(reinterpret_cast<const float*>(At<unsigned char*>(base.owner, 0x34) + 0x40), 4) != nullptr;
    }
    if (!blocked) {
        tunnelKind = 5;
        blocked = FindTunnel(reinterpret_cast<const float*>(At<unsigned char*>(base.owner, 0x34) + 0x40), 5) != nullptr;
    }
    if (!blocked) {
        tunnelKind = 7;
        blocked = FindTunnel(reinterpret_cast<const float*>(At<unsigned char*>(base.owner, 0x34) + 0x40), 7) != nullptr;
    }
    if (!blocked) {
        tunnelKind = 0xa;
        void* const last = FindTunnel(reinterpret_cast<const float*>(At<unsigned char*>(base.owner, 0x34) + 0x40), 0xa);
        blocked = last != nullptr && At<unsigned short>(last, 0x1a) != 1;
    }

    if (!blocked) {
        tunnelKind = 0;
        if (inTunnel != 0) {
            inTunnel = 0;
            if (At<int>(At<void*>(base.owner, 0x34), 0x228) == 0) {
                AnnounceTunnel_4c5c00(0);

                unsigned char* table = reinterpret_cast<unsigned char*>(NFS_AT(data_008EFC90));
                asm("" : "+r"(table));
                int level = *reinterpret_cast<const int*>(table + reverbIndex * 4);
                if (level >= 0xc) {
                    level = 9;
                }
                RequestReverb(static_cast<unsigned>(level), 0);
            }
        }
    } else if (inTunnel == 0) {
        inTunnel = 1;
        if (At<int>(At<void*>(base.owner, 0x34), 0x228) == 0) {
            AnnounceTunnel_4c5c00(1);

            const int step = tunnelKind;
            int level;
            if (step == 3) {
                level = 5;
            } else if (step < 3 || step > 5) {
                level = 3;
            } else {
                level = 6;
            }
            RequestReverb(static_cast<unsigned>(level), 0);
        }
    }

    publishedInTunnel = inTunnel;
    if (At<int>(At<void*>(base.owner, 0x34), 0x228) == 0) {
        NFS_OBJ(bss_00912120, .field_00) = static_cast<unsigned>(tunnelKind);
    }
}

// 0x004c8e00: every stage sees the original frame word.
void TunnelSoundController::Update(const volatile unsigned& stepWord) {

    void* const manager = NFS_OBJ(bss_00911F68);
    if (manager != nullptr) {
        FindByField10_4d9680(manager, reinterpret_cast<void*>(At<unsigned>(base.owner, 0x10)));
    }
    // Native 0x004c8e1a loads the incoming word only after lookup, then
    // holds it in EDI across all subsequent stage callbacks.
    const unsigned argument = stepWord;
    UpdateTunnelState();
    UpdateDriveBy(__builtin_bit_cast(float, argument));
    UpdateReverb();
    UpdateReflection(argument);
    const int mode = At<int>(At<void*>(base.owner, 0x34), 0x228);
    if (mode == 1 || mode == 2) {
        UpdateOcclusion(__builtin_bit_cast(float, argument));
    }
}

}  // namespace nfs::audio
