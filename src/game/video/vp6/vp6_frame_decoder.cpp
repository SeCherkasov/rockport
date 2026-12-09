#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/string/formatting/formatter.h"
#include "game/file/streams/registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
int ParseHeader_8018fe(void* decoder);
void TimeStamp_7fdd78(unsigned* stamp);
}
namespace nfs::sweep44 {
void InitBitReader_80135f(void* reader, const unsigned char* bytes);
void InitCoderFromBytes_8012e4(void* reader, const unsigned char* bytes);
void ExtendBorders_7fe49d(void* planes, unsigned char* frame);
}

namespace nfs::video {
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template<class T> T* Pointer(unsigned address) { return reinterpret_cast<T*>(address); }
volatile Word& WordAt(unsigned address) { return *Pointer<volatile Word>(address); }

constinit Word lateFrameCount{};

volatile Word& LateFrameCount() {
    return lateFrameCount;
}

// Native frame starts at EBP-8: begin,end,saved EBP,return,data,mark.
// Its actual timestamp cells and caller words remain observable to callbacks.
class FrameTransaction final {
public:
    FrameTransaction(void* decoder, volatile unsigned* frame, unsigned savedEbx,
                     unsigned savedEdi)
        : decoder_(decoder), frame_(frame), savedEbx_(savedEbx), savedEdi_(savedEdi) {}

    bool ReadHeader() {
        TimeStamp_7fdd78(Pointer<unsigned>(Address(frame_)));
        const unsigned mark = frame_[5];
        const unsigned data = frame_[4];
        Field(0x1e8) = mark;
        ::nfs::sweep44::InitBitReader_80135f(Part(0x4510), Pointer<const unsigned char>(data));
        return ParseHeader_8018fe(decoder_) != 0;
    }

    void ReadRemainingStream() {
        // Native saves EBX after the header gate, then EDI after this read.
        // Keep those actual cells: later publications can alias saved words.
        frame_[-1] = savedEbx_;
        const unsigned mode = Field(0x948);
        frame_[-2] = savedEdi_;
        if (mode != 0 || Flag(0x19d) == 0) {
            const unsigned offset = Field(0x4520);
            const unsigned second = offset + frame_[4];
            if (Field(0x4524) != 0) {
                Field(0x190) = 0;
                Field(0x194) = 0;
                Field(0x198) = second;
            } else {
                ::nfs::sweep44::InitCoderFromBytes_8012e4(Part(0x170),
                    Pointer<const unsigned char>(second));
            }
        }
    }

    void DecodeAndPublishBuffers() {
        Vp6FrameDecoder::DecodeFrameBlocks(decoder_);
        const unsigned previous = Field(0x254);
        const unsigned decoded = Field(0x244);
        Field(0x254) = decoded;
        unsigned golden = Field(0x26c);
        if (golden == 0) golden = previous;
        const unsigned current = Field(0x254);
        Field(0x244) = golden;
        const unsigned planes = Field(0x29c);
        Field(0x26c) = 0;
        ::nfs::sweep44::ExtendBorders_7fe49d(Pointer<void>(planes),
                                          Pointer<unsigned char>(current));
        if (Flag(0x1ac) == 0 || Field(0x69c) != 0) {
            const unsigned reference = Field(0x24c);
            Field(0x26c) = reference;
            const unsigned published = Field(0x254);
            Field(0x24c) = published;
        }
        using Tick = void();
        auto* tick = *Pointer<Tick* volatile>(NFS_AT(bss_009C6810));
        tick();
    }

    void PublishStatistics() {
        if (Flag(0x1ac) == 0) {
            const unsigned source = Field(0x13c);
            const unsigned sample = WordAt(source);
            Field(0x6a4) = sample;
        } else {
            const unsigned source = Field(0x13c);
            const unsigned sample = WordAt(source);
            const unsigned previous = Field(0x6a4);
            Field(0x6a4) = (sample + previous * 3u + 2u) >> 2;
        }
        TimeStamp_7fdd78(Pointer<unsigned>(Address(frame_) + 4u));
        const unsigned end = frame_[1];
        const unsigned begin = frame_[0];
        const unsigned divisor = Field(0x1a4);
        const unsigned spent = (end - begin) / divisor;
        const unsigned previous = Field(0x918);
        Field(0x914) = spent;
        Field(0x918) = previous == 0 ? spent : (previous * 7u + spent) >> 3;
    }

    void ReportLateFrame() {
        const unsigned frameNumber = Field(0x160);
        if (frameNumber > Field(0x1e8)) {
            auto* file = ::nfs::file::StreamService::OpenDefaultSharing(
                Pointer<const char>(NFS_AT(rdata_008C3888)),
                Pointer<const char>(NFS_AT(rdata_008A2AF4, 0x18)));
            // These values are late reads after fopen, in native PUSH order.
            const unsigned mark = Field(0x1e8);
            const unsigned frame = Field(0x160);
            const unsigned count = LateFrameCount();
            ::nfs::str::format::PrintfFormatter::PrintStream(file,
                Pointer<const char>(NFS_AT(rdata_008C3870, 8)), count, frame, mark);
            ::nfs::file::StreamService::Close(static_cast<::nfs::file::Stream*>(file));
        }
        const unsigned count = LateFrameCount();
        LateFrameCount() = count + 1u;
    }

private:
    volatile Word& Field(unsigned offset) { return WordAt(Address(decoder_) + offset); }
    volatile Byte& Flag(unsigned offset) { return *Pointer<volatile Byte>(Address(decoder_) + offset); }
    void* Part(unsigned offset) { return Pointer<void>(Address(decoder_) + offset); }
    void* decoder_;
    volatile unsigned* frame_;
    unsigned savedEbx_;
    unsigned savedEdi_;
};
} // namespace

__attribute__((noipa, force_align_arg_pointer))
int Vp6FrameDecoder::DecodeIncoming(void* decoder, volatile unsigned* frame,
                                   unsigned savedEbx, unsigned savedEdi) {
    FrameTransaction transaction(decoder, frame, savedEbx, savedEdi);
    if (!transaction.ReadHeader()) return -1;
    transaction.ReadRemainingStream();
    transaction.DecodeAndPublishBuffers();
    transaction.PublishStatistics();
    transaction.ReportLateFrame();
    return 0;
}

// Retain native EBP-8/-4 timestamp cells and S+4/+8 borrowed arguments.
// The private aligned helper frame starts below a reserved transport area.
__attribute__((naked, noipa))
NFS_TAKES_ESI_CDECL int Vp6FrameDecoder::Decode(unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ecx\n\tpush %%ecx\n\tlea -8(%%ebp),%%eax\n\tsub $32,%%esp\n\t"
        "push %%edi\n\tpush %%ebx\n\tpush %%eax\n\tpush %%esi\n\tcall %P[body]\n\t"
        "test %%eax,%%eax\n\tjne 1f\n\tmov -16(%%ebp),%%edi\n\tmov -12(%%ebp),%%ebx\n\t"
        "1: leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&DecodeIncoming) : "memory");
}

// Exact immediate consumer: ESI receives decoder and two stack words are
// forwarded to the transaction; its full EAX status passes through unchanged.
__attribute__((naked, noipa))
int Vp6FrameDecoder::Feed(void*, const unsigned char*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "push 16(%%ebp)\n\tmov 8(%%ebp),%%esi\n\tpush 12(%%ebp)\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&Decode) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007fc3b4, nfs::video::Vp6FrameDecoder::Decode);
NFS_DIAGNOSTIC_CODE(0x007fc3b4, nfs::video::Vp6FrameDecoder::Decode);
NFS_BIND_CODE(0x007fc55d, nfs::video::Vp6FrameDecoder::Feed);
NFS_DIAGNOSTIC_CODE(0x007fc55d, nfs::video::Vp6FrameDecoder::Feed);
