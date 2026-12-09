#include "game/audio/streams/ginsu_bank_header.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
template<class T> volatile T& Field(unsigned base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(base + offset);
}

// The file header supplies six DWORDs. The following two integer tables each
// have a sentinel row; their offsets and every cursor use native low-32 wrap.
class HeaderParseSession {
public:
    HeaderParseSession(GinsuBankState* owner, volatile unsigned* incoming)
        : owner_(reinterpret_cast<unsigned>(owner)), incoming_(incoming),
          bank_(incoming[0]) {}
    char Run() {
        ResetDescriptor();
        if (!HasGnsu2Tag()) return 0;
        ReadDescriptor();
        LocateTables();
        FindMinimumGap();
        PublishMinimum();
        return 1;
    }
private:
    void ResetDescriptor() const {
        for (unsigned offset = 4; offset <= 0x18; offset += 4)
            Field<unsigned>(owner_, offset) = 0;
    }
    bool HasGnsu2Tag() const {
        return Field<unsigned char>(bank_, 0) == 'G' &&
               Field<unsigned char>(bank_, 1) == 'n' &&
               Field<unsigned char>(bank_, 2) == 's' &&
               Field<unsigned char>(bank_, 3) == 'u' &&
               Field<unsigned char>(bank_, 4) == '2';
    }
    void ReadDescriptor() const {
        for (unsigned offset = 4; offset <= 0x18; offset += 4) {
            const unsigned word = Field<unsigned>(bank_, offset + 4);
            Field<unsigned>(owner_, offset) = word;
        }
    }
    void LocateTables() {
        const unsigned body = bank_ + 0x20u;
        const unsigned firstCount = Field<unsigned>(owner_, 0xc);
        Field<unsigned>(owner_, 0x1c) = body;
        second_ = body + firstCount * 4u + 4u;
        gatedCount_ = Signed(Field<unsigned>(owner_, 0x10));
        const unsigned tail = second_ + Bits(gatedCount_) * 4u + 4u;
        Field<unsigned>(owner_, 0x24) = tail;
        minimum_ = Signed(Field<unsigned>(owner_, 0x14));
        Field<unsigned>(owner_, 0x20) = second_;
        Field<unsigned>(owner_, 0xac) = 0xffffffffu;
        // Native [ESP+0x0c] after two pushes is original incoming S4.
        incoming_[0] = Bits(minimum_);
    }
    void FindMinimumGap() {
        // The positive gate precedes publications; the loop count is fresh
        // after those stores and the first original-S4 write. Even a fresh
        // zero still enters the native do-loop and decrements with wrap.
        if (gatedCount_ <= 0) return;
        unsigned remaining = Field<unsigned>(owner_, 0x10);
        unsigned cursor = second_;
        do {
            const unsigned following = Field<unsigned>(cursor, 4);
            const unsigned current = Field<unsigned>(cursor, 0);
            const int gap = Signed(following - current);
            if (gap < minimum_) minimum_ = gap;
            cursor += 4u;
            --remaining;
        } while (remaining != 0);
        incoming_[0] = Bits(minimum_);
    }
    void PublishMinimum() const {
        // FILD is signed and reads the actual incoming word. Its conversion
        // to the stored F32 uses the running x87 control word.
        asm volatile("fildl %1\n\tfstps %0"
            : "=m"(Field<float>(owner_, 0x28)) : "m"(incoming_[0])
            : "st", "memory");
    }
    unsigned owner_;
    volatile unsigned* incoming_;
    const unsigned bank_;
    unsigned second_ = 0;
    int gatedCount_ = 0;
    int minimum_ = 0;
};
} // namespace

__attribute__((noipa, force_align_arg_pointer))
char GinsuBankHeader::ParseIncoming(GinsuBankState* owner, volatile unsigned* incoming) {
    return HeaderParseSession(owner, incoming).Run();
}
__attribute__((naked, noipa))
char NFS_THISCALL GinsuBankHeader::Parse(GinsuBankState*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&GinsuBankHeader::ParseIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e1280, nfs::audio::GinsuBankHeader::Parse);
NFS_DIAGNOSTIC_CODE(0x004e1280, nfs::audio::GinsuBankHeader::Parse);
