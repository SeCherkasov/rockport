#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_channel_map.h"
#include "game/audio/voices/voice_description_table.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit const VoiceChannelMapImage voiceChannelMapImage{
    -1000000.0f,
    -1000000.0f,
    {
        {0x00, 0x80, 0x80, 0x80, 0x80, 0x80},
        {0x80, 0x00, 0x01, 0x80, 0x80, 0x80},
        {0x80, 0x80, 0x80, 0x80, 0x80, 0x80},
        {0x80, 0x00, 0x01, 0x02, 0x03, 0x80},
        {0x80, 0x80, 0x80, 0x80, 0x80, 0x80},
        {0x01, 0x00, 0x02, 0x03, 0x04, 0x05},
    },
    -1.0f,
};
#endif

namespace {

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T>
T Read(const void* base, unsigned offset = 0) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

unsigned char* Table() {
    return Read<unsigned char*>(reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())));
}

unsigned char* Record(unsigned char* base, int index, unsigned offset = 0) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) +
                                           static_cast<unsigned>(index) * 0x90u + offset);
}

void WriteHalf(void* base, unsigned offset, short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value, sizeof value);
}

using ContainsFn = int(int value, int count);

class GroupAcquisition final {
public:
    GroupAcquisition(int count, int priority, int* handle, int first, int limit)
        : list_(::nfs::OpaqueAt<short>(NFS_AT(bss_009C225C))),
          count_(count), priority_(priority), handle_(handle), first_(first), limit_(limit) {}

    int Run();

private:
    void InitializeSelection();
    void SelectFreeVoices();
    void ReclaimVoices();
    void SortSelection();
    void ActivateSelection();
    void LinkGroup();

    short* const list_;
    const int count_;
    const int priority_;
    int* const handle_;
    const int first_;
    const int limit_;
    int chosen_ = 0;
};

void GroupAcquisition::InitializeSelection() {
    if (count_ > 0) {
        ::nfs::FillWords(list_, 0xffffffffu, static_cast<unsigned>(count_) >> 1);
        if ((count_ & 1) != 0) {
            list_[count_ - 1] = -1;
        }
    }
    Global<int>(NFS_AT(bss_009C2268)) += 0x100;
    if (Global<int>(NFS_AT(bss_009C2268)) < 0) {
        Global<int>(NFS_AT(bss_009C2268)) = 0;
    }
}

void GroupAcquisition::SelectFreeVoices() {
    if (count_ <= 0) {
        return;
    }
    int remaining = count_;
    do {
        unsigned oldest = 0xffffffffu;
        int winner = -1;
        unsigned char* cursor = Record(Table(), first_, 0x2c);
        for (int voice = first_; voice < limit_; ++voice, cursor += 0x90) {
            if (cursor[0x41] != 0) {
                continue;
            }
            if (::nfs::CodeAt<ContainsFn>(0x0081f3efu)(voice, chosen_) != 0) {
                continue;
            }
            const unsigned stamp = Read<unsigned>(cursor);
            if (stamp < oldest) {
                oldest = stamp;
                winner = voice;
            }
        }
        if (winner >= 0) {
            list_[chosen_] = static_cast<short>(winner);
            ++chosen_;
        }
    } while (--remaining != 0);
}

void GroupAcquisition::ReclaimVoices() {
    for (int turn = chosen_; turn < count_; ++turn) {
        int bar = priority_;
        if (Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.setupGroups)) == 0) {
            --bar;
        }
        unsigned oldest = 0xffffffffu;
        int winner = -1;
        unsigned char* cursor = Record(Table(), first_, 0x2a);
        for (int voice = first_; voice < limit_; ++voice, cursor += 0x90) {
            if (::nfs::CodeAt<ContainsFn>(0x0081f3efu)(voice, chosen_) != 0) {
                continue;
            }
            const unsigned level = cursor[0];
            if (level >= 0x65u) {
                continue;
            }
            const int held = static_cast<int>(level);
            if (held < bar) {
                oldest = Read<unsigned>(cursor, 2);
                bar = held;
                winner = voice;
            } else if (held == bar) {
                const unsigned stamp = Read<unsigned>(cursor, 2);
                if (stamp < oldest) {
                    oldest = stamp;
                    winner = voice;
                }
            }
        }
        if (winner < 0) {
            continue;
        }
        list_[chosen_] = static_cast<short>(winner);
        ++chosen_;
        if (chosen_ >= count_) {
            break;
        }
    }
}

void GroupAcquisition::SortSelection() {
    const int last = count_ - 1;
    for (;;) {
        bool sorted = true;
        for (int i = 0; i < last; ++i) {
            const short low = list_[i];
            const short high = list_[i + 1];
            if (low > high) {
                list_[i] = high;
                list_[i + 1] = low;
                sorted = false;
            }
        }
        if (sorted) {
            break;
        }
    }
}

void GroupAcquisition::ActivateSelection() {
    for (int i = 0; i < chosen_; ++i) {
        unsigned char* const base = Table();
        unsigned char* const record = Record(base, list_[i]);
        if (record[0x6d] != 0) {
            int running = Read<int>(record);
            if (running < 0) {
                running = Read<int>(Record(base, Read<short>(record, 0x28)));
            }
            VoiceDescriptionTable::StopGroup(running);
        }
        record[0x6d] = 1;
        StoreWord(record, 0x2c, Global<uint32_t>(NFS_ADDR(AudioCallbackState().library.serviceTicks)));
        record[0x2a] = static_cast<unsigned char>(priority_);
    }
}

void GroupAcquisition::LinkGroup() {
    StoreWord(Record(Table(), list_[0]), 0, Read<int>(handle_));
    WriteHalf(Record(Table(), list_[0]), 4, list_[0]);
    WriteHalf(Record(Table(), list_[0]), 0x28, -1);
    for (int i = 1; i < chosen_; ++i) {
        WriteHalf(Record(Table(), list_[0]), 4 + i * 2, list_[i]);
        StoreWord(Record(Table(), list_[i]), 0, -1);
        WriteHalf(Record(Table(), list_[i]), 0x28, list_[0]);
    }
}

int GroupAcquisition::Run() {
    InitializeSelection();
    SelectFreeVoices();
    ReclaimVoices();
    if (chosen_ != count_) {
        return -9;
    }
    SortSelection();
    StoreWord(handle_, 0, list_[0] | Global<int>(NFS_AT(bss_009C2268)));
    const int result = list_[0];
    ActivateSelection();
    LinkGroup();
    return result;
}

}  // namespace

int VoiceDescriptionTable::AcquireGroup(int count, int priority, int* handle,
                                       int first, int limit) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // The six selection words end at the separate handle serial (0x0081f435).
    // An empty request cannot supply the leader read by LinkGroup either.
    if (count < 1 || count > kVoiceGroupChannelLimit) return -9;
#endif
    GroupAcquisition operation(count, priority, handle, first, limit);
    return operation.Run();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081f413, nfs::audio::VoiceDescriptionTable::AcquireGroup);
NFS_DIAGNOSTIC_CODE(0x0081f413, nfs::audio::VoiceDescriptionTable::AcquireGroup);
