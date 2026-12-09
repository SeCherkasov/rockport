#pragma once

#include <cstddef>

namespace nfs::audio {

struct AudioSettingsLimits {
    unsigned short minimumRate;
    unsigned short maximumRate;
    unsigned char minimumMode;
    unsigned char maximumMode;
    unsigned char maximumVoiceChannels;
    unsigned char unk_07[4];
    unsigned char allowsOptionalFormat;
    unsigned char unk_0c[0x10];
};
static_assert(sizeof(AudioSettingsLimits) == 0x1c);

struct AudioSettingsFormat {
    unsigned unk_00;
    unsigned channelShift;
    unsigned short entryCount;
    unsigned short rate;
    unsigned char unk_0c[2];
    unsigned char voiceChannels;
    unsigned char unk_0f[4];
    unsigned char mixerMode;
    unsigned updateRateBits;
    unsigned char setupGroups;
    unsigned char pendingFlags;
    unsigned char optionalFormat;
    unsigned char unk_1b;
    unsigned char deviceByte;
    unsigned char unk_1d[5];
    unsigned char streamSlotLimit;
    unsigned char firstChannels;
    unsigned char secondChannels;
    unsigned char unk_25[2];
    unsigned char level;
    unsigned char markerCount;
    unsigned char unk_29;
    unsigned short markers[33];
    unsigned short speakerAngles[3];
    unsigned char unk_72[0x2a];
};
static_assert(offsetof(AudioSettingsFormat, rate) == 0xa);
static_assert(offsetof(AudioSettingsFormat, voiceChannels) == 0xe);
static_assert(offsetof(AudioSettingsFormat, firstChannels) == 0x23);
static_assert(offsetof(AudioSettingsFormat, secondChannels) == 0x24);
static_assert(offsetof(AudioSettingsFormat, markerCount) == 0x28);
static_assert(offsetof(AudioSettingsFormat, markers) == 0x2a);
static_assert(offsetof(AudioSettingsFormat, speakerAngles) == 0x6c);
static_assert(sizeof(AudioSettingsFormat) == 0x9c);

struct AudioSettingsExtension {
    unsigned unk_00[2];
    unsigned callbackWord;
    unsigned unk_0c[2];
};
static_assert(offsetof(AudioSettingsExtension, callbackWord) == 8);
static_assert(sizeof(AudioSettingsExtension) == 0x14);

// Snapshot copies the entire page. Adopt copies format and extension only.
struct AudioSettingsSnapshot {
    AudioSettingsLimits limits;
    AudioSettingsFormat format;
    AudioSettingsExtension extension;
};
static_assert(offsetof(AudioSettingsSnapshot, format) == 0x1c);
static_assert(offsetof(AudioSettingsSnapshot, extension) == 0xb8);
static_assert(sizeof(AudioSettingsSnapshot) == 0xcc);

// The backup is a separate copy of the same format, not a second page.
struct AudioSettingsPageStorage {
    AudioSettingsSnapshot page;
    AudioSettingsFormat backup;
};
static_assert(offsetof(AudioSettingsPageStorage, backup) == 0xcc);
static_assert(sizeof(AudioSettingsPageStorage) == 0x168);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioSettingsPageStorage audioSettingsPageStorage;
#else
inline constexpr unsigned kComparisonAudioSettingsPage = 0x009C2020u;
#endif

[[gnu::always_inline]] inline AudioSettingsPageStorage& AudioSettingsState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioSettingsPageStorage;
#else
    return *reinterpret_cast<AudioSettingsPageStorage*>(kComparisonAudioSettingsPage);
#endif
}

}  // namespace nfs::audio
