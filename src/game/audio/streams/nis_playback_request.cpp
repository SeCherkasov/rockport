#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "game/audio/banks/sound_selection.h"
#include "game/nis/registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* Slot_6ff2d0(int index);
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}
template<class Fn> Fn* Method(void* object, unsigned offset) {
    return Field<Fn*>(Field<void*>(object, 0), offset);
}

// These words describe physical callback EAX, including its upper bytes.
// Only AL is a status; the rest is passed through without interpretation.
using PlaybackResult = unsigned NFS_THISCALL(void*, unsigned, unsigned, unsigned);
using ChannelResult = unsigned NFS_THISCALL(void*, int);
using ProgressResult = unsigned(void*, unsigned);

class IncomingRequest final {
public:
    explicit IncomingRequest(volatile unsigned* words) : words_(words) {}
    unsigned Key() const { return words_[0]; }
    unsigned Choice() const { return words_[1]; }
    unsigned char Selector() const { return Byte(2); }
    unsigned char KeepReport() const { return Byte(3); }
private:
    unsigned char Byte(unsigned index) const {
        return *reinterpret_cast<volatile unsigned char*>(words_ + index);
    }
    volatile unsigned* const words_;
};

class NisCatalog final {
public:
    static unsigned ChoiceMask(unsigned choice) {
        return choice >= 1 && choice <= 13 ? 1u << (choice - 1) : 0x2000u;
    }
    static int Find(unsigned key) {
        const volatile nis::Entry* const entries = nis::SequenceEntries();
        for (unsigned index = 0; index != nis::kEntryCount; ++index) {
            if (entries[index].hash == key) {
                return static_cast<int>(index);
            }
        }
        return -1;
    }
    static unsigned Descriptor(int index) {
        const volatile nis::Entry* const entries = nis::SequenceEntries();
        return entries[index].bit;
    }
};

class RequestPublication final {
public:
    explicit RequestPublication(SFXObj_NISStream* stream) : stream_(stream) {}
    void Open(unsigned key, unsigned char keepReport) const {
        Field<unsigned char>(stream_, 0x28) = 0;
        Field<unsigned>(stream_, 0x2c) = key;
        if (keepReport == 0) Field<unsigned>(stream_, 0x30) = 0;
    }
    unsigned Finish(void* owner, bool exclusive, bool ending) const {
        void* const context = Slot_6ff2d0(0);
        const unsigned result = Method<PlaybackResult>(context, 0x28)(
            context, ending ? 2u : 0u,
            reinterpret_cast<unsigned>(&SFXObj_NISStream::BeginPlayback), 0);
        void* const attached = Field<void*>(stream_, 0x0c);
        Field<unsigned>(attached, ending ? 0x1c : 0x18) = exclusive ? 0 : 0x7fff;
        if (owner != nullptr) {
            const unsigned flags = Field<unsigned>(owner, 0x114);
            Field<unsigned>(owner, 0x114) = exclusive ? flags & ~0x200u : flags | 0x200u;
        }
        if (static_cast<unsigned char>(result) == 0) NisAudioCues().playbackReady = 1;
        return result;
    }
    static unsigned Missing() {
        NisAudioCues().playbackReady = 1;
        void* const label = reinterpret_cast<void*>(NFS_AT(rdata_00898DB8));
        SoundChannelFlags::Apply(0, 6, label);
        SoundChannelFlags::Apply(0, 7, label);
        SoundChannelFlags::Apply(0, 8, label);
        SoundChannelFlags::Apply(0, 9, label);
        return SoundChannelFlags::Apply(0, 10, label) & ~0xffu;
    }
private:
    SFXObj_NISStream* const stream_;
};

SoundStreamBuffer* ChannelBuffer(void* context) {
    return reinterpret_cast<SoundStreamBuffer*>(
        reinterpret_cast<unsigned>(Field<void*>(context, 0x2c)) + 4);
}

// Keep the actual incoming cells live across providers. In particular the
// selector and key are read again after lookup, not copied into a value packet.
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL RequestIncoming(SFXObj_NISStream* stream,
                                     volatile unsigned* words) {
    const IncomingRequest incoming(words);
    const unsigned char keepReport = incoming.KeepReport();
    const unsigned key = incoming.Key();
    const RequestPublication publication(stream);
    publication.Open(key, keepReport);
    void* const context = Slot_6ff2d0(0);
    const unsigned char initialSelector = incoming.Selector();
    NisAudioCues().initialSelector = initialSelector;
    if (initialSelector == 1 || ChannelBuffer(context)->IsPlaying() != 0) {
        SFXObj_NISStream::StopPlayback();
    }
    unsigned mask = NisCatalog::ChoiceMask(incoming.Choice());
    const int index = NisCatalog::Find(key);
    if (index < 0) return RequestPublication::Missing();
    if (index != 0) mask = 0x2000;
    void* const audioOwner = NFS_OBJ(bss_00911FA8, .field_00);
    (void)audioOwner; // The accepted lookup overwrites its incoming ECX.
    void* const owner = Lookup_4aeaa0(0x40010010u);
    if (index <= 0x23) {
        unsigned char selector;
        if (index <= 0x11) {
            // Native's remaps of 0x18/0x1a are beneath this <=0x11 gate,
            // and therefore cannot write the incoming selector byte.
            NisAudioCues().currentCueKey = incoming.Key();
            selector = incoming.Selector();
        } else {
            selector = incoming.Selector();
            const unsigned currentKey = incoming.Key();
            NisAudioCues().currentCueKey = currentKey;
        }
        NFS_OBJ(data_008EFD80, .unk_00) = 1;
        const bool exclusive = selector == 1;
        if (exclusive) {
            SoundChannelFlags::Apply(0, 8, reinterpret_cast<void*>(NFS_AT(rdata_00898DB0)));
        }
        const unsigned descriptor = NisCatalog::Descriptor(index);
        const unsigned mode = exclusive ? 4u : 1u;
        if (index <= 0x11) SoundSelection::Start(descriptor, mode, mask);
        else SoundSelection::Blacklist(mask, descriptor, mode);
        return publication.Finish(owner, exclusive, false);
    }
    const unsigned descriptor = NisCatalog::Descriptor(index);
    NFS_OBJ(data_008EFD80, .unk_00) = 0;
    SoundSelection::End(descriptor, 1, 0x2000);
    return publication.Finish(owner, false, true);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_THISCALL ReportRequestIncoming(SFXObj_NISStream* stream,
                                           volatile unsigned* words) {
    const unsigned report = words[2];
    const unsigned selector = words[3];
    Field<unsigned>(stream, 0x30) = report;
    const unsigned choice = words[1];
    const unsigned key = words[0];
    NFS_OBJ(data_008EFD78) = 0;
    return SFXObj_NISStream::RequestPlayback(stream, key, choice, selector, 1);
}

struct PlaybackProgress final {
    SoundStreamBuffer* buffer;
    unsigned duration;
    static PlaybackProgress Latch(bool runCallbacks) {
        SoundStreamBuffer* const buffer = ChannelBuffer(Slot_6ff2d0(0));
        unsigned duration = NFS_OBJ(data_008EFD7C);
        if (duration == 0) {
            if (runCallbacks) SoundCallbackRegistry::Dispatch();
            duration = buffer->TimeRemaining();
            NFS_OBJ(data_008EFD7C) = duration;
        }
        return {buffer, duration};
    }
    static unsigned Query(int channel) {
        void* const context = Slot_6ff2d0(0);
        return Method<ChannelResult>(context, 0x44)(context, channel);
    }
};
} // namespace

// Both entries pass the original argument homes into aligned C++ stages.
// The helpers consume one stack word; the public methods consume four.
__attribute__((naked)) unsigned NFS_THISCALL
SFXObj_NISStream::RequestPlayback(SFXObj_NISStream*, unsigned, unsigned,
                                   unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 :: "i"(&RequestIncoming));
    __builtin_unreachable();
}

__attribute__((naked)) unsigned NFS_THISCALL
SFXObj_NISStream::RequestWithProgress(SFXObj_NISStream*, unsigned, unsigned,
                                       unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 :: "i"(&ReportRequestIncoming));
    __builtin_unreachable();
}

__attribute__((force_align_arg_pointer)) unsigned NFS_THISCALL
SFXObj_NISStream::UpdateProgress(SFXObj_NISStream* stream, unsigned) {
    if (Field<unsigned char>(stream, 0x28) != 0 && NisAudioCues().playbackReady != 0) {
        const unsigned status = PlaybackProgress::Query(2);
        const PlaybackProgress progress = PlaybackProgress::Latch(true);
        if (static_cast<unsigned char>(status) != 0) {
            Field<unsigned char>(stream, 0x28) = 0;
            NisAudioCues().playbackReady = 0;
            Field<unsigned char>(stream, 0x29) = 0;
        }
        return progress.duration;
    }
    if (NisAudioCues().secondaryQueryRequested != 0 && NisAudioCues().secondaryQueryReady != 0) {
        const unsigned status = PlaybackProgress::Query(7);
        if (static_cast<unsigned char>(status) != 0) {
            NisAudioCues().secondaryQueryRequested = 0;
            NisAudioCues().secondaryQueryReady = 0;
        }
        return status;
    }
    if (Field<unsigned>(stream, 0x30) == 0) return 0;
    const PlaybackProgress progress = PlaybackProgress::Latch(false);
    const unsigned played = progress.buffer->Position();
    NFS_OBJ(data_008EFD78) = played;
    void* const context = Field<void*>(stream, 0x2c);
    ProgressResult* const report = Field<ProgressResult*>(stream, 0x30);
    return report(context, played);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e7d30, nfs::audio::SFXObj_NISStream::RequestPlayback);
NFS_DIAGNOSTIC_CODE(0x004e7d30, nfs::audio::SFXObj_NISStream::RequestPlayback);
NFS_BIND_CODE(0x004e0890, nfs::audio::SFXObj_NISStream::UpdateProgress);
NFS_DIAGNOSTIC_CODE(0x004e0890, nfs::audio::SFXObj_NISStream::UpdateProgress);
NFS_BIND_CODE(0x004f0990, nfs::audio::SFXObj_NISStream::RequestWithProgress);
NFS_DIAGNOSTIC_CODE(0x004f0990, nfs::audio::SFXObj_NISStream::RequestWithProgress);
