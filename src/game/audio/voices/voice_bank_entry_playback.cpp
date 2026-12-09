#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_header_parser.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int Invalid_8263a6(int handle);
int Spread_826377(int width);
int ValidateHandle_81f7cb(int handle);

namespace {

template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constexpr unsigned kList = 0x33u;
constexpr unsigned kStamp = 0x3fu;
constexpr unsigned kGroup = 0x40u;
constexpr unsigned kOpened = 0x41u;
constexpr unsigned kVelocity = 0x42u;
constexpr unsigned kMore = 0x43u;
constexpr unsigned kResult = 0x44u;
constexpr unsigned kKey = 0x45u;
constexpr unsigned kCount = 0x46u;

using StampFn = int();

// Header bytes, the unbounded list and counters retain their shared block.
class BankEntryPlayback final {
public:
    BankEntryPlayback(void* bank, unsigned char* entry, void* ownerWord1,
                      void* ownerWord2, unsigned char* request, int* frame)
        : bank_(bank), entry_(entry), ownerWord1_(ownerWord1), ownerWord2_(ownerWord2),
          request_(request), frame_(frame), header_(reinterpret_cast<unsigned char*>(frame)) {}

    int Run();

private:
    bool Initialize();
    bool StartMatchingHeaders();
    bool CompactRetainedVoices();
    void PublishClaimStamp();
    void StopStartedGroups();

    void* bank_;
    unsigned char* entry_;
    void* const ownerWord1_;
    void* const ownerWord2_;
    unsigned char* const request_;
    int* const frame_;
    unsigned char* const header_;
    int voice_;
};

bool BankEntryPlayback::Initialize() {
    frame_[kCount] = 0;
    frame_[kOpened] = 0;
    frame_[kGroup] = 0;
    frame_[kResult] = -9;
    if (entry_ == nullptr) {
        return false;
    }
    if (bank_ == nullptr) {
        bank_ = entry_;
    }
    entry_ += 4;
    frame_[kKey] = At<signed char>(request_, 2);
    frame_[kVelocity] = At<signed char>(request_, 3);
    frame_[kStamp] = ::nfs::CodeAt<StampFn>(0x008237b9u)();
    voice_ = 0;
    return true;
}

bool BankEntryPlayback::StartMatchingHeaders() {
    do {
        frame_[kMore] = StreamHeaderParser::Parse(&entry_, header_);
        if (frame_[kOpened] == 0) {
            if (At<short>(header_, 0) != 0) {
                frame_[kGroup] = Spread_826377(At<short>(header_, 0));
            }
            frame_[kOpened] = 1;
        }
        if (frame_[kVelocity] >= At<signed char>(header_, 8) &&
            frame_[kVelocity] <= At<signed char>(header_, 9) &&
            frame_[kKey] >= At<signed char>(header_, 0xa) &&
            frame_[kKey] <= At<signed char>(header_, 0xb)) {
            voice_ = VoiceGroupPlayback::StartFromHeader(
                reinterpret_cast<int>(ownerWord1_), reinterpret_cast<int>(ownerWord2_),
                bank_, request_, header_, frame_[kKey], frame_[kVelocity], frame_[kGroup]);
            frame_[kResult] = voice_;
            if (voice_ < 0) {
                return false;
            }
            const int slot = frame_[kCount];
            ++frame_[kCount];
            frame_[kList + slot] = voice_;
            VoiceGroupPlayback::FlushPendingBankEvents(header_, voice_, 1);
        }
    } while (frame_[kMore] != 0);
    return true;
}

bool BankEntryPlayback::CompactRetainedVoices() {
    const int total = frame_[kCount];
    frame_[kMore] = total;
    frame_[kCount] = 0;
    if (total > 0) {
        for (int i = 0; i < frame_[kMore]; ++i) {
            const int started = frame_[kList + i];
            if (Invalid_8263a6(started) == 0) {
                const int slot = frame_[kCount];
                ++frame_[kCount];
                frame_[kList + slot] = started;
            }
        }
        if (frame_[kCount] != 0) {
            return true;
        }
    }
    voice_ = frame_[kResult];
    return false;
}

void BankEntryPlayback::StopStartedGroups() {
    for (int i = 0; i < frame_[kCount]; ++i) {
        VoiceDescriptionTable::StopGroup(frame_[kList + i]);
    }
}

void BankEntryPlayback::PublishClaimStamp() {
    if (frame_[kCount] == 1) {
        const int index = ValidateHandle_81f7cb(frame_[kList]);
        if (index >= 0) {
            unsigned char* const record =
                Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
            At<unsigned char>(record, 0x26) = 0;
            At<unsigned char>(record, 0x27) = 0;
        }
    } else {
        unsigned char* record = ::nfs::Opaque<unsigned char*>(nullptr);
        for (int i = 0; i < frame_[kCount]; ++i) {
            const int index = ValidateHandle_81f7cb(frame_[kList + i]);
            if (index >= 0) {
                record = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
                At<unsigned char>(record, 0x26) =
                    static_cast<unsigned char>(frame_[kStamp]);
                At<unsigned char>(record, 0x27) = 0;
            }
        }
        At<unsigned char>(record, 0x27) = 1;
    }
}

int BankEntryPlayback::Run() {
    if (!Initialize()) {
        return -8;
    }
    if (!StartMatchingHeaders() || !CompactRetainedVoices()) {
        StopStartedGroups();
        return voice_;
    }
    PublishClaimStamp();
    return frame_[kResult];
}

}  // namespace

int VoiceGroupPlayback::StartBankEntry(void* bank, unsigned char* entry,
                                      void* ownerWord1, void* ownerWord2,
                                      unsigned char* request) {
    int frame[0x47];
    int* const shared = ::nfs::Opaque(&frame[0]);
    BankEntryPlayback operation(bank, entry, ownerWord1, ownerWord2, request, shared);
    return operation.Run();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00823c3e, nfs::audio::VoiceGroupPlayback::StartBankEntry);
NFS_DIAGNOSTIC_CODE(0x00823c3e, nfs::audio::VoiceGroupPlayback::StartBankEntry);
