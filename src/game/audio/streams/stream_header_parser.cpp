#include "game/audio/streams/stream_header_parser.h"
#include "game/audio/device/sound_profile_tables.h"
#include "game/audio/voices/voice_channel_adjustments.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int Step_824ff0(void* tagReader);
namespace {
using CursorWord = unsigned __attribute__((may_alias));
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

// Keep the native scratch layout, including the neighboring tag values used
// by the original-address comparison path.
struct __attribute__((may_alias)) HeaderParseWorkspace {
    unsigned highData[0x2e];
    unsigned lowData[0x2b];
    unsigned highValues[0x2e];
    unsigned channelOffsets[6];
    unsigned lowValues[0x2b];
    unsigned tagReader[5];
};
static_assert(offsetof(HeaderParseWorkspace, lowData) == 0xb8);
static_assert(offsetof(HeaderParseWorkspace, highValues) == 0x164);
static_assert(offsetof(HeaderParseWorkspace, channelOffsets) == 0x21c);
static_assert(offsetof(HeaderParseWorkspace, tagReader) == 0x2e0);
static_assert(sizeof(HeaderParseWorkspace) == 0x2f4);

class WorkspaceWords {
    unsigned base;
public:
    explicit WorkspaceWords(void* storage) : base(reinterpret_cast<unsigned>(storage)) {}
    volatile unsigned& operator[](unsigned index) const {
        return *reinterpret_cast<volatile unsigned*>(base + index * 4u);
    }
};

class HeaderParseSession {
    static constexpr unsigned kExtendedData = 0, kTagData = 0x2e, kExtendedValues = 0x59;
    static constexpr unsigned kChannelOffsets = 0x87, kTagValues = 0x8d;
    HeaderParseWorkspace workspace;
    volatile unsigned* incoming;
    void* output;
    WorkspaceWords words;
    volatile unsigned* tagReader;

    void Initialize() {
        for (unsigned i = 1; i != 6; ++i) words[kChannelOffsets + i] = 0;
        const unsigned start = *reinterpret_cast<const volatile unsigned*>(incoming[0]);
        tagReader[0] = start;
        At<unsigned>(output, 0xc8) = start;
        for (unsigned i = 0; i != 0x2b; ++i) words[kTagData + i] = 0;
        for (unsigned i = 0; i != 0x2e; ++i) words[kExtendedData + i] = 0;
        for (unsigned i = 0; i != 6; ++i) {
            At<unsigned>(output, 0x98 + i * 4) = 0;
            At<unsigned short>(output, 0xb0 + i * 2) = 0;
        }
        words[kTagValues + 8] = 0xffffffffu;
        words[kExtendedValues + 6] = 0xffffffffu;
        words[kExtendedValues + 7] = 0xffffffffu;
        words[kTagValues + 1] = 0;
        words[kTagValues + 2] = 0x7f;
        words[kTagValues + 3] = 0;
        words[kTagValues + 4] = 0x7f;
        words[kTagValues + 6] = 0;
        words[kTagValues + 7] = 0x3c;
        words[kTagValues + 9] = 1;
        words[kTagValues + 10] = 0;
        words[kTagValues + 12] = 0x40;
        words[kTagValues + 13] = 0;
        words[kTagValues + 14] = 0x7f;
        words[kTagValues + 15] = 0;
        words[kTagValues + 16] = 0;
        words[kTagValues + 17] = 0;
        words[kTagValues + 18] = 0;
        words[kTagValues + 19] = 0;
        At<unsigned char>(output, 0x17) = 0;
        words[kTagValues + 0x17] = 0;
        // A separately supplied phase count can still advance from the default
        // envelope into the adjacent callback word.
        words[kTagValues + 0x19] = NFS_ADDR(SoundProfileState().defaultEnvelope[0]);
        words[kTagValues + 0x1a] = 0;
        words[kTagValues + 0x26] = 0;
        words[kTagValues + 0x27] = 0;
        words[kTagValues + 0x28] = 0;
        words[kTagValues + 0x29] = 0;
        words[kTagValues + 0x2a] = 0;
        words[kTagValues + 0x1c] = 0x7f;
        words[kTagValues + 0x1d] = 0;
        words[kTagValues + 0x1e] = 0;
        words[kTagValues + 0x1f] = 0;
        words[kTagValues + 0x20] = 0;
        words[kTagValues + 0x21] = 0;
        words[kTagValues + 0x22] = 0;
        words[kTagValues + 0x23] = 0;
        words[kTagValues + 0x24] = 0;
        words[kTagValues + 0x25] = 1;
        words[kExtendedValues + 0] = 0;
        words[kExtendedValues + 2] = 1;
        words[kExtendedValues + 4] = 0x5622;
        words[kExtendedValues + 5] = 0;
        words[kExtendedValues + 8] = 0;
        words[kExtendedValues + 0x1c] = 0;
        words[kExtendedValues + 9] = 0;
        words[kExtendedValues + 0x1d] = 0;
        words[kExtendedValues + 0x14] = 0;
        words[kExtendedValues + 0x1e] = 0;
        words[kExtendedValues + 0x15] = 0;
        words[kExtendedValues + 0x1f] = 0;
        words[kExtendedValues + 0x22] = 0;
        words[kExtendedValues + 0x26] = 0;
        words[kExtendedValues + 0x23] = 0;
        words[kExtendedValues + 0x27] = 0;
        words[kExtendedValues + 0x20] = 0xa;
        words[kExtendedValues + 0xc] = 0;

        incoming[1] = 0;
    }
    void ReadTags() {
        while (Step_824ff0(const_cast<unsigned*>(tagReader)) != 0) {
            const int tag = __builtin_bit_cast(int, tagReader[1]);
            if (tag < 0x2b) {
                words[kTagValues + tag] = tagReader[2];
                const unsigned data = tagReader[3];
                words[kTagData + tag] = data;
                if (tag == 0x14) {
                    const int slot = At<signed char>(output, 0x17);
                    At<unsigned>(output, 0x34 + slot * 4) = data;
                    const int again = At<signed char>(output, 0x17);
                    At<unsigned>(output, 0x44 + again * 4) = tagReader[4];
                    At<unsigned char>(output, 0x17) =
                        static_cast<unsigned char>(At<unsigned char>(output, 0x17) + 1u);
                }
            } else if (tag >= 0x80 && tag < 0xae) {
                const unsigned index = static_cast<unsigned>(tag - 0x80);
                words[kExtendedValues + index] = tagReader[2];
                const unsigned data = tagReader[3];
                words[kExtendedData + index] = data;
                if (tag == 0x98) {
                    At<unsigned>(output, 0x98) = data;
                    At<unsigned short>(output, 0xb0) = static_cast<unsigned short>(tagReader[4]);
                } else if (tag == 0x99) {
                    At<unsigned>(output, 0x9c) = data;
                    At<unsigned short>(output, 0xb2) = static_cast<unsigned short>(tagReader[4]);
                } else if (tag == 0x9a) {
                    At<unsigned>(output, 0xa0) = data;
                    At<unsigned short>(output, 0xb4) = static_cast<unsigned short>(tagReader[4]);
                } else if (tag == 0x9b) {
                    At<unsigned>(output, 0xa4) = data;
                    At<unsigned short>(output, 0xb6) = static_cast<unsigned short>(tagReader[4]);
                } else if (tag == 0xa4) {
                    At<unsigned>(output, 0xa8) = data;
                    At<unsigned short>(output, 0xb8) = static_cast<unsigned short>(tagReader[4]);
                } else if (tag == 0xa5) {
                    At<unsigned>(output, 0xac) = data;
                    At<unsigned short>(output, 0xba) = static_cast<unsigned short>(tagReader[4]);
                }
            } else if (tag == 0xfe) {
                incoming[1] = 1;
                break;
            }
        }

    }
    void Publish() {
        At<unsigned char>(output, 0x8) = static_cast<unsigned char>(words[kTagValues + 1]);
        At<unsigned char>(output, 0x9) = static_cast<unsigned char>(words[kTagValues + 2]);
        At<unsigned char>(output, 0xa) = static_cast<unsigned char>(words[kTagValues + 3]);
        At<unsigned char>(output, 0xb) = static_cast<unsigned char>(words[kTagValues + 4]);
        At<unsigned char>(output, 0xc) = static_cast<unsigned char>(words[kTagValues + 6]);
        At<unsigned char>(output, 0xd) = static_cast<unsigned char>(words[kTagValues + 7]);
        At<unsigned char>(output, 0xe) = static_cast<unsigned char>(words[kTagValues + 8]);
        At<unsigned char>(output, 0xf) = static_cast<unsigned char>(words[kTagValues + 9]);
        At<unsigned char>(output, 0x10) = static_cast<unsigned char>(words[kTagValues + 10]);
        At<unsigned char>(output, 0x11) = static_cast<unsigned char>(words[kTagValues + 12]);
        At<unsigned char>(output, 0x12) = static_cast<unsigned char>(words[kTagValues + 13]);
        At<unsigned char>(output, 0x14) = static_cast<unsigned char>(words[kTagValues + 14]);
        At<unsigned char>(output, 0x15) = static_cast<unsigned char>(words[kTagValues + 15]);
        const unsigned heldOffset18 = words[kTagValues + 18];
        At<unsigned short>(output, 0x4) = static_cast<unsigned short>(words[kTagValues + 16]);
        At<unsigned short>(output, 0x6) = static_cast<unsigned short>(words[kTagValues + 17]);
        const unsigned heldOffset23 = words[kTagValues + 23];
        At<unsigned>(output, 0x20) = words[kTagData + 0x12] + heldOffset18;
        At<unsigned char>(output, 0x16) = static_cast<unsigned char>(words[kTagValues + 19]);
        const unsigned heldOffset25 = words[kTagValues + 25];
        At<unsigned>(output, 0x24) = words[kTagData + 0x17] + heldOffset23;
        At<unsigned>(output, 0x28) = words[kTagData + 0x19] + heldOffset25;
        At<unsigned>(output, 0x80) = words[kTagValues + 0x1a];
        const unsigned heldOffset29 = words[kTagValues + 29];
        At<unsigned>(output, 0x84) = words[kTagValues + 0x26];
        At<unsigned>(output, 0x88) = words[kTagValues + 0x27];
        At<unsigned>(output, 0x8c) = words[kTagValues + 0x28];
        At<unsigned>(output, 0x90) = words[kTagValues + 0x29];
        At<unsigned>(output, 0x94) = words[kTagValues + 0x2a];
        At<unsigned char>(output, 0x1a) = static_cast<unsigned char>(words[kTagValues + 0x1c]);
        const unsigned heldOffset32 = words[kTagValues + 32];
        At<unsigned>(output, 0x2c) = words[kTagData + 0x1d] + heldOffset29;
        At<unsigned char>(output, 0x1b) = static_cast<unsigned char>(words[kTagValues + 0x1e]);
        At<unsigned char>(output, 0x1c) = static_cast<unsigned char>(words[kTagValues + 0x1f]);
        At<unsigned>(output, 0x30) = words[kTagData + 0x20] + heldOffset32;
        At<unsigned char>(output, 0x1d) = static_cast<unsigned char>(words[kTagValues + 0x21]);
        At<unsigned short>(output, 0x54) = static_cast<unsigned short>(words[kTagValues + 0x22]);
        At<unsigned char>(output, 0x1e) = static_cast<unsigned char>(words[kTagValues + 0x23]);
        At<unsigned short>(output, 0x0) = static_cast<unsigned short>(words[kTagValues + 0x24]);
        At<unsigned char>(output, 0x1f) = static_cast<unsigned char>(words[kTagValues + 0x25]);
        At<unsigned char>(output, 0x2) = static_cast<unsigned char>(words[kExtendedValues + 0]);
        At<unsigned char>(output, 0x13) = static_cast<unsigned char>(words[kExtendedValues + 0x20]);
        At<unsigned short>(output, 0x56) = static_cast<unsigned short>(words[kExtendedValues + 4]);
        At<unsigned>(output, 0x58) = words[kExtendedValues + 5];
        At<unsigned>(output, 0x5c) = words[kExtendedValues + 6];
        At<unsigned>(output, 0x60) = words[kExtendedValues + 7];
        At<unsigned short>(output, 0x18) = static_cast<unsigned short>(words[kExtendedValues + 0xc]);
        At<unsigned>(output, 0x64) = words[kExtendedData + 0xa];
        At<unsigned>(output, 0x68) = words[kExtendedValues + 8];
        words[kChannelOffsets + 0] = words[kExtendedValues + 0x1c];
        At<unsigned>(output, 0x6c) = words[kExtendedValues + 9];
        const unsigned secondOffset = words[kExtendedValues + 0x1d];
        const signed char count = static_cast<signed char>(words[kExtendedValues + 2]);
        words[kChannelOffsets + 1] = secondOffset;
        At<unsigned>(output, 0x70) = words[kExtendedValues + 0x14];
        words[kChannelOffsets + 2] = words[kExtendedValues + 0x1e];
        At<unsigned>(output, 0x74) = words[kExtendedValues + 0x15];
        words[kChannelOffsets + 3] = words[kExtendedValues + 0x1f];
        At<unsigned>(output, 0x78) = words[kExtendedValues + 0x22];
        words[kChannelOffsets + 4] = words[kExtendedValues + 0x26];
        At<unsigned>(output, 0x7c) = words[kExtendedValues + 0x23];
        words[kChannelOffsets + 5] = words[kExtendedValues + 0x27];

        At<signed char>(output, 0x3) = count;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        // Leave the original count for AcquireGroup to reject. No level
        // storage or channel-offset entry exists for a seventh channel.
        if (count > kVoiceGroupChannelLimit) return;
#endif
        if (count > 0) {
            unsigned place = reinterpret_cast<unsigned>(output) + 0xbcu;
            int i = 0;
            do {
                if (Global<int>(NFS_AT(bss_009C1FDC)) == 1 &&
                    At<signed char>(output, 0x3) == 2) {
                    words[kChannelOffsets + i] = 0;
                }
                const int channels = At<signed char>(output, 0x3);
                *reinterpret_cast<volatile unsigned short*>(place) = static_cast<unsigned short>(
                    VoiceChannelAdjustments::ReadVolatile(
                        static_cast<unsigned>(channels), static_cast<unsigned>(i)) +
                    static_cast<unsigned short>(words[kChannelOffsets + i]));
                ++i;
                place += 2;
            } while (i < At<signed char>(output, 0x3));
        }
    }
public:
    explicit HeaderParseSession(volatile unsigned* words)
        : incoming(words), output(reinterpret_cast<void*>(words[1])),
          words(&workspace), tagReader(workspace.tagReader) {}
    int Run() {
        Initialize();
        ReadTags();
        Publish();
        // Native reloads the caller's first cell after every output store.
        *reinterpret_cast<volatile CursorWord*>(incoming[0]) = tagReader[0];
        return __builtin_bit_cast(int, incoming[1]);
    }
};
} // namespace

int StreamHeaderParser::ParseIncoming(volatile unsigned* incoming) {
    return HeaderParseSession(incoming).Run();
}

__attribute__((naked, noipa)) int StreamHeaderParser::Parse(unsigned char**, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[parse]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [parse] "i"(&ParseIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00823e83, nfs::audio::StreamHeaderParser::Parse);
NFS_DIAGNOSTIC_CODE(0x00823e83, nfs::audio::StreamHeaderParser::Parse);
