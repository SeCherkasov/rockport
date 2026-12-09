#include "game/audio/voices/voice_channel_adjustments.h"
#include "game/audio/streams/sound_header_decoder.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void ZeroFill_822050(void*, int);
int Step_824ff0(void*);
void* CopyBlock_819670(void*, const void*, unsigned);
void ReadHeader_825069(unsigned, unsigned char*, unsigned char*, unsigned char*, unsigned*);
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> T* Pointer(unsigned word) { return reinterpret_cast<T*>(word); }

// Flags immediately follow the five words written by Step; do not split the
// scratch image into unrelated locals when a tag payload aliases the image.
struct ReaderWorkspace {
    unsigned cursor;
    unsigned tag;
    unsigned value;
    unsigned payload;
    unsigned length;
    unsigned flags;
};
static_assert(sizeof(ReaderWorkspace) == 24);

class HeaderDecodeSession {
    volatile unsigned* incoming;
    void* format;
    void* stream;
    void* layout;
    volatile ReaderWorkspace reader;

    void TakePayload(unsigned pointerOffset, unsigned lengthOffset) {
        void* const block = AudioRecordArena::Allocate(reader.length);
        const unsigned bytes = reader.length;
        At<unsigned>(stream, pointerOffset) = reinterpret_cast<unsigned>(block);
        const unsigned source = reader.payload;
        CopyBlock_819670(block, Pointer<const void>(source), bytes);
        At<unsigned>(stream, lengthOffset) = reader.length;
    }
    void ReadTags() {
        if (Step_824ff0(const_cast<ReaderWorkspace*>(&reader)) == 0) return;
        incoming[1] = reinterpret_cast<unsigned>(stream) + 0x58u;
        do {
            const unsigned append = incoming[1];
            switch (reader.tag) {
                case 0xa0: At<unsigned char>(format, 0x3) = static_cast<unsigned char>(reader.value); break;
                case 0x9c: At<unsigned short>(stream, 0xc) = static_cast<unsigned short>(reader.value); break;
                case 0x9d: At<unsigned short>(stream, 0xe) = static_cast<unsigned short>(reader.value); break;
                case 0x9e: At<unsigned short>(stream, 0x10) = static_cast<unsigned short>(reader.value); break;
                case 0x9f: At<unsigned short>(stream, 0x12) = static_cast<unsigned short>(reader.value); break;
                case 0xa6: At<unsigned short>(stream, 0x14) = static_cast<unsigned short>(reader.value); break;
                case 0xa7: At<unsigned short>(stream, 0x16) = static_cast<unsigned short>(reader.value); break;
                case 0x80: At<unsigned char>(stream, 0x7) = static_cast<unsigned char>(reader.value); break;
                case 0x82: At<unsigned char>(format, 0x2) = static_cast<unsigned char>(reader.value); break;
                case 0x84: At<unsigned short>(format, 0x0) = static_cast<unsigned short>(reader.value); break;
                case 0x85: At<unsigned>(layout, 0x0) = static_cast<unsigned>(reader.value); break;
                case 0x13: At<unsigned char>(stream, 0x5) = static_cast<unsigned char>(reader.value); break;
                case 0xa: At<unsigned char>(stream, 0x6) = static_cast<unsigned char>(reader.value); break;
                case 0x6: At<unsigned char>(stream, 0x2) = static_cast<unsigned char>(reader.value); break;
                case 0x88: At<unsigned>(layout, 0x4) = static_cast<unsigned>(reader.value); break;
                case 0x89: At<unsigned>(layout, 0x8) = static_cast<unsigned>(reader.value); break;
                case 0x94: At<unsigned>(layout, 0xc) = static_cast<unsigned>(reader.value); break;
                case 0x95: At<unsigned>(layout, 0x10) = static_cast<unsigned>(reader.value); break;
                case 0xa2: At<unsigned>(layout, 0x14) = static_cast<unsigned>(reader.value); break;
                case 0xa3: At<unsigned>(layout, 0x18) = static_cast<unsigned>(reader.value); break;
                case 0x98: TakePayload(0x18, 0x30); break;
                case 0x99: TakePayload(0x1c, 0x34); break;
                case 0x9a: TakePayload(0x20, 0x38); break;
                case 0x9b: TakePayload(0x24, 0x3c); break;
                case 0xa4: TakePayload(0x28, 0x40); break;
                case 0xa5: TakePayload(0x2c, 0x44); break;
                case 0x8c: reader.flags = reader.value; break;
                case 0x14:
                    *Pointer<volatile unsigned>(append - 0x10u) = reader.payload;
                    *Pointer<volatile unsigned>(append) = reader.length;
                    incoming[1] = append + 4u;
                    break;
                default: break;
            }
        } while (Step_824ff0(const_cast<ReaderWorkspace*>(&reader)) != 0);
    }
    void PublishChannels() {
        At<unsigned short>(stream, 8) = static_cast<unsigned short>(reader.flags);
        int channel = static_cast<int>(At<unsigned char>(format, 2)) - 1;
        if (channel < 0) return;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        // The seventh offset would be past the 0x1c-byte layout.
        if (channel >= kVoiceGroupChannelLimit) return;
#endif
        unsigned slot = reinterpret_cast<unsigned>(layout) + 4u + static_cast<unsigned>(channel) * 4u;
        unsigned angle = reinterpret_cast<unsigned>(stream) + 0xcu + static_cast<unsigned>(channel) * 2u;
        do {
            if (*Pointer<const volatile int>(NFS_AT(bss_009C1FDC)) == 1 &&
                At<unsigned char>(format, 2) == 2)
                *Pointer<volatile unsigned short>(angle) = 0;
            const unsigned channels = At<unsigned char>(format, 2);
            const unsigned short adjustment = VoiceChannelAdjustments::ReadVolatile(
                channels, static_cast<unsigned>(channel));
            const unsigned short previous = *Pointer<const volatile unsigned short>(angle);
            *Pointer<volatile unsigned short>(angle) = static_cast<unsigned short>(previous + adjustment);
            const unsigned short flags = At<unsigned short>(stream, 8);
            if ((flags & 4u) != 0 || flags == 0) {
                const unsigned bias = incoming[0];
                *Pointer<volatile unsigned>(slot) = *Pointer<const volatile unsigned>(slot) + bias;
            }
            --channel;
            angle -= 2u;
            slot -= 4u;
        } while (channel >= 0);
    }
public:
    explicit HeaderDecodeSession(volatile unsigned* words) : incoming(words) {}
    void Run() {
        reader.flags = 0;
        format = Pointer<void>(incoming[2]);
        ZeroFill_822050(format, 4);
        stream = Pointer<void>(incoming[3]);
        ZeroFill_822050(stream, 0x68);
        ZeroFill_822050(Pointer<void>(incoming[4]), 0x1c);
        unsigned char* const data = Pointer<unsigned char>(incoming[1]);
        const unsigned char first = *reinterpret_cast<const volatile unsigned char*>(data);
        const bool pt = first == 'P' && At<unsigned char>(data, 1) == 'T';
        if (!pt && first == 'G' && At<unsigned char>(data, 1) == 'S' &&
            At<unsigned char>(data, 2) == 'T' && At<unsigned char>(data, 3) == 'R') {
            ReadHeader_825069(0, data, static_cast<unsigned char*>(format),
                             static_cast<unsigned char*>(stream), Pointer<unsigned>(incoming[4]));
            const unsigned foreign = incoming[5];
            if (foreign != 0) *Pointer<volatile unsigned char>(foreign) = 1;
            return;
        }
        const unsigned foreign = incoming[5];
        if (foreign != 0) *Pointer<volatile unsigned char>(foreign) = 0;
        SoundHeaderDecoder::Initialize(stream);
        reader.cursor = reinterpret_cast<unsigned>(data) + 4u;
        layout = Pointer<void>(incoming[4]);
        At<unsigned short>(format, 0) = 0x5622;
        At<unsigned char>(format, 2) = 1;
        At<unsigned char>(format, 3) = 10;
        At<unsigned>(layout, 0) = 0;
        ReadTags();
        PublishChannels();
    }
};
} // namespace

int SoundHeaderDecoder::Initialize(void* stream) {
    At<unsigned char>(stream, 2) = 0;
    At<unsigned short>(stream, 0) = 0;
    At<unsigned char>(stream, 3) = 0x7f;
    At<unsigned char>(stream, 4) = 0x40;
    At<unsigned char>(stream, 5) = 0;
    At<unsigned char>(stream, 6) = 0;
    At<unsigned char>(stream, 7) = 0;
    At<unsigned short>(stream, 8) = 0;
    for (unsigned i = 0; i != 4; ++i) {
        At<unsigned>(stream, 0x48 + i * 4) = 0;
        At<unsigned>(stream, 0x58 + i * 4) = 0;
    }
    for (unsigned i = 0; i != 6; ++i) {
        At<unsigned short>(stream, 0xc + i * 2) = 0;
        At<unsigned>(stream, 0x18 + i * 4) = 0;
    }
    return 0;
}
void SoundHeaderDecoder::DecodeIncoming(volatile unsigned* incoming) {
    HeaderDecodeSession(incoming).Run();
}
__attribute__((naked, noipa)) void SoundHeaderDecoder::Decode(unsigned, const void*, void*, void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[decode]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [decode] "i"(&DecodeIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00821c7c, nfs::audio::SoundHeaderDecoder::Decode);
NFS_DIAGNOSTIC_CODE(0x00821c7c, nfs::audio::SoundHeaderDecoder::Decode);
NFS_BIND_CODE(0x0081e2cb, nfs::audio::SoundHeaderDecoder::Initialize);
NFS_DIAGNOSTIC_CODE(0x0081e2cb, nfs::audio::SoundHeaderDecoder::Initialize);
