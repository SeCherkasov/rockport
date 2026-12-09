#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/voice_member_weight_tables.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/voice_channel_adjustments.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/voices/voice_description_table.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int Spread_826377(int width);
unsigned AdvanceCounter_81eb58();

namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Group823804Fn = int(int group);
using Random823804Fn = unsigned();
using Arm823804Fn = void(int voice);
using Submit823804Fn = int(unsigned char* header, void* bank, int voice,
                           unsigned a, unsigned b, unsigned c);

class HeaderGroupPlayback final {
public:
    HeaderGroupPlayback(int owner, int owner2, void* bank, unsigned char* request,
                        unsigned char* header, int key, int velocity, int pitch)
        : owner_(owner), owner2_(owner2), bank_(bank), request_(request), header_(header),
          key_(key), velocity_(velocity), pitch_(pitch),
          bend_(At<signed char>(request, 1)), level_(At<signed char>(request, 5)) {}

    int Run();

private:
    void ConfigureLeader();
    void PublishMembers();
    void ConfigureMemberWords();
    void FillMemberLevels();
    void RollBack();

    const int owner_;
    const int owner2_;
    void* const bank_;
    unsigned char* const request_;
    unsigned char* const header_;
    const int key_;
    const int velocity_;
    const int pitch_;
    const int bend_;
    const int level_;
    int cursor_ = 0;
    int result_;
    int route_;
    int voice_;
    int offset_;
    int scaled_;
    unsigned char* record_;
};

void HeaderGroupPlayback::ConfigureLeader() {
    int volume = At<signed char>(header_, 0x11);
    if (At<signed char>(header_, 0x12) != 0) {
        volume += ::nfs::Named<Group823804Fn>(&::nfs::audio::Spread_826377)(
            At<signed char>(header_, 0x12));
        if (volume < 0) {
            volume = 0;
        } else if (volume > 0x7f) {
            volume = 0x7f;
        }
    }
    At<unsigned short>(record_, 0x4c) = static_cast<unsigned short>(
        VoiceDescriptionTable::LookupVolumeWord(volume));
    unsigned pitchWord = At<unsigned short>(header_, 0x4);
    At<unsigned short>(record_, 0x88) = static_cast<unsigned short>(pitchWord);
    pitchWord += static_cast<unsigned>(
        (key_ - At<signed char>(header_, 0xd)) * 0x64);
    At<unsigned short>(record_, 0x88) = static_cast<unsigned short>(pitchWord);
    if (pitch_ != 0) {
        At<unsigned short>(record_, 0x88) =
            static_cast<unsigned short>(pitchWord + pitch_);
    }
    if (At<short>(header_, 0x6) != 0) {
        At<unsigned short>(record_, 0x88) = static_cast<unsigned short>(
            At<unsigned short>(record_, 0x88) +
            ::nfs::Named<Group823804Fn>(&::nfs::audio::Spread_826377)(
                At<short>(header_, 0x6)));
    }
    At<unsigned>(record_, 0x78) = At<unsigned>(header_, 0x24);

    int send = At<signed char>(header_, 0x14);
    if (At<signed char>(header_, 0x15) != 0) {
        send += ::nfs::Named<Group823804Fn>(&::nfs::audio::Spread_826377)(
            At<signed char>(header_, 0x15));
    }
    if (send > 0x7f) {
        send = 0x7f;
    }
    if (send < 0) {
        send = 0;
    }
    scaled_ = send * velocity_ / 0x7f;
    At<unsigned short>(record_, 0x86) = static_cast<unsigned short>(
        At<signed char>(header_, 0x10) * 0x64);
    At<unsigned char>(record_, 0x68) = static_cast<unsigned char>(bend_);
    ::nfs::StoreWord<unsigned>(record_, 0x70, At<unsigned>(header_, 0x28));
    At<int>(record_, 0x40) = At<signed char>(header_, 0x1a) << 16;
    int* const envelope = At<int*>(record_, 0x70);
    const int span = envelope[0];
    At<int>(record_, 0x44) = span;
    if (span < 0) {
        At<int>(record_, 0x44) = 0x7fffffff;
    }
    const int rise = static_cast<int>(
        (static_cast<unsigned>(envelope[1]) << 16) -
        At<unsigned>(record_, 0x40));
    At<int>(record_, 0x3c) = rise / At<int>(record_, 0x44);
    At<unsigned>(record_, 0x80) = At<unsigned>(header_, 0x30);
    At<unsigned char>(record_, 0x6a) = At<unsigned char>(header_, 0x1d);
    At<unsigned short>(record_, 0x84) = At<unsigned short>(header_, 0x54);
    if (At<unsigned char>(header_, 0x1c) != 0) {
        const unsigned pick =
            ::nfs::Named<Random823804Fn>(&::nfs::audio::AdvanceCounter_81eb58)();
        const unsigned divisor = static_cast<unsigned>(
            static_cast<int>(At<signed char>(header_, 0x1c)));
        At<unsigned char>(record_, 0x6b) =
            static_cast<unsigned char>(pick % divisor);
    } else {
        At<unsigned char>(record_, 0x6b) = 0;
    }
    if (At<unsigned char>(header_, 0x1e) != 0) {
        const unsigned pick =
            ::nfs::Named<Random823804Fn>(&::nfs::audio::AdvanceCounter_81eb58)();
        const unsigned divisor = At<unsigned char>(header_, 0x1d);
        At<unsigned char>(record_, 0x6c) =
            static_cast<unsigned char>(pick % divisor);
    } else {
        At<unsigned char>(record_, 0x6c) = 0;
    }
    At<unsigned short>(record_, 0x6e) = At<unsigned short>(request_, 0xe);
    At<unsigned short>(record_, 0x8a) = 0;
    At<unsigned short>(record_, 0x8c) = At<unsigned short>(request_, 0xc);
    VoiceDescriptionTable::RecomputePitch(voice_);
    At<unsigned short>(record_, 0x12) = static_cast<unsigned short>(owner_);
    At<unsigned short>(record_, 0x10) = static_cast<unsigned short>(owner2_);
    At<unsigned>(record_, 0x18) = At<unsigned>(header_, 0x60);
    At<unsigned>(record_, 0x14) = At<unsigned>(header_, 0x58);
    At<unsigned short>(record_, 0x20) = At<unsigned short>(header_, 0x56);
    At<unsigned char>(record_, 0x22) = At<unsigned char>(header_, 0x13);
    At<unsigned char>(record_, 0x23) = At<unsigned char>(header_, 0x3);
}

void HeaderGroupPlayback::PublishMembers() {
    volatile float panSlot = static_cast<float>(
        static_cast<long double>(At<signed char>(request_, 0x0)) *
        NFS_OBJ(earlySharedFloatOneOver127));
    const float panRounded = panSlot;
    unsigned panWord;
    __builtin_memcpy(&panWord, &panRounded, 4);

    const auto* const adjustments = VoiceChannelAdjustments::Base();
    for (int i = 0; i < At<signed char>(header_, 0x3); ++i) {
        const int channels = At<signed char>(header_, 0x3);
        const unsigned short delta = static_cast<unsigned short>(
            At<unsigned short>(header_, 0xbc + i * 2) -
            VoiceChannelAdjustments::Read(adjustments, channels, i));
        const int member = At<short>(record_, 0x4 + i * 2);
        At<unsigned short>(record_, 0x50 + i * 2) = delta;
        unsigned char* const other =
            Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + member * 0x90;
        At<unsigned short>(other, 0x24) =
            static_cast<unsigned short>(route_);
        At<unsigned char>(other, 0x2b) = static_cast<unsigned char>(scaled_);
        At<unsigned char>(other, 0x5f) = At<unsigned char>(request_, 0x4);
        At<unsigned>(other, 0x38) = panWord;
        At<unsigned>(other, 0x74) = At<unsigned>(header_, 0x20);
        At<float>(other, 0x30) = 0.0f;
        At<unsigned char>(other, 0x5c) = At<unsigned char>(header_, 0xf);
        At<unsigned char>(other, 0x5e) = At<unsigned char>(header_, 0xe);
        At<unsigned char>(other, 0x5d) = 0;
        At<unsigned>(other, 0x40) = At<unsigned>(record_, 0x40);
        At<unsigned>(other, 0x44) = At<unsigned>(record_, 0x44);
        At<unsigned>(other, 0x3c) = At<unsigned>(record_, 0x3c);
        At<unsigned>(other, 0x70) = At<unsigned>(record_, 0x70);
        At<unsigned char>(other, 0x69) = At<unsigned char>(header_, 0x1b);
        At<unsigned char>(other, 0x6b) = At<unsigned char>(record_, 0x6b);
        At<unsigned>(other, 0x7c) = At<unsigned>(header_, 0x2c);
        ::nfs::CodeAt<Arm823804Fn>(0x008218a0u)(member);
        At<unsigned char>(other, 0x4e) = i == 5 ? 1 : 0;
    }
}

void HeaderGroupPlayback::ConfigureMemberWords() {
    if (At<unsigned char>(header_, 0x3) == 1) {
        At<unsigned short>(record_, 0x1c) = static_cast<unsigned short>(
            At<unsigned short>(record_, 0x50) +
            At<unsigned short>(request_, 0x8) +
            At<unsigned short>(record_, 0x4c));
        At<unsigned short>(record_, 0x1e) = At<unsigned short>(request_, 0xa);
    } else {
        const int channels = At<signed char>(header_, 0x3);
        const unsigned char* const spread =
            ::nfs::OpaqueAt<const unsigned char>(::nfs::audio::PrimaryVoiceMemberWeights()) +
            (channels + Global<int>(NFS_AT(bss_009C1FDC)) * 6) * 6;
        for (int i = 0; i < At<signed char>(header_, 0x3); ++i) {
            const int member = At<short>(record_, 0x4 + i * 2);
            const unsigned short base =
                static_cast<unsigned short>(spread[i] << 8);
            unsigned char* const other =
                Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + member * 0x90;
            At<unsigned short>(other, 0x1c) = base;
            const unsigned short own =
                At<unsigned short>(record_, 0x50 + i * 2);
            At<unsigned short>(other, 0x1e) = 0;
            At<unsigned short>(other, 0x1c) =
                static_cast<unsigned short>(own + base);
        }
    }
}

void HeaderGroupPlayback::FillMemberLevels() {
    const long double wide =
        static_cast<long double>(level_) * NFS_OBJ(earlySharedFloatOneOver127);
    for (int i = 0; i < At<signed char>(header_, 0x3); ++i) {
        const int member = At<short>(record_, 0x4 + i * 2);
        unsigned char* const other =
            Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + member * 0x90;
        At<unsigned char>(other, 0x60) = static_cast<unsigned char>(level_);
        for (int j = 0; j < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++j) {
            At<float*>(other, 0x64)[j] = static_cast<float>(wide);
        }
    }
}

void HeaderGroupPlayback::RollBack() {
    for (int i = 0; i < At<signed char>(header_, 0x3); ++i) {
        unsigned char* const table = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
        VoiceDescriptionTable::SettleGroupClaim(At<short>(table, offset_ + 4 + i * 2));
    }
}

int HeaderGroupPlayback::Run() {
    result_ = -9;
    for (;;) {
        route_ = VoiceGroupPlayback::SelectNextRoute(&cursor_, header_);
        if (route_ == 0) {
            return result_;
        }
        int first;
        int limit;
        SoundSettingsPage::ReadIndexRange(
            route_, reinterpret_cast<unsigned*>(&first),
            reinterpret_cast<unsigned*>(&limit));
        voice_ = VoiceDescriptionTable::AcquireGroup(
            At<signed char>(header_, 0x3), At<signed char>(header_, 0xc),
            &result_, first, limit);
        if (voice_ < 0) {
            continue;
        }
        offset_ = voice_ * 0x90;
        record_ = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + offset_;
        ConfigureLeader();
        PublishMembers();
        ConfigureMemberWords();
        FillMemberLevels();
        if (::nfs::CodeAt<Submit823804Fn>(0x008262dau)(
                header_, bank_, voice_, At<unsigned short>(request_, 0xe),
                At<unsigned short>(request_, 0x14),
                At<unsigned short>(request_, 0x16)) >= 0) {
            return result_;
        }
        RollBack();
        result_ = -9;
    }
}

}  // namespace

int VoiceGroupPlayback::StartFromHeader(int owner, int owner2, void* bank,
                                       unsigned char* request, unsigned char* header,
                                       int key, int velocity, int pitch) {
    HeaderGroupPlayback operation(owner, owner2, bank, request, header, key, velocity, pitch);
    return operation.Run();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00823804, nfs::audio::VoiceGroupPlayback::StartFromHeader);
NFS_DIAGNOSTIC_CODE(0x00823804, nfs::audio::VoiceGroupPlayback::StartFromHeader);
