#include "game/memory/pools/platform_block_transfers.h"

#include <bit>

#include "core/original.h"
#include "game/memory/pools/platform_block_transfer_storage.h"

namespace nfs::memory {
// Existing CPU-specific implementations remain outside the scalar transfer owner.
void* CopyMmx_7f129d(void*, const void*, unsigned);
void* FillMmx_7f1387(void*, unsigned, unsigned);
void* CopyStreamMmx_7f143b(void*, const void*, unsigned);
void* FillStreamMmx_7f15d1(void*, unsigned, unsigned);
void* CopySse_7f1685(void*, const void*, unsigned);
void* FillSse_7f1791(void*, unsigned, unsigned);

namespace {
typedef unsigned Word __attribute__((may_alias, aligned(1)));
typedef unsigned short Half __attribute__((may_alias, aligned(1)));

// Addresses and counts wrap as 32-bit integers. Volatile, unaligned cells keep
// each load immediately before its store; overlap never becomes memcpy/memmove.
class BlockTransferCursor {
public:
    BlockTransferCursor(unsigned destination, unsigned source, unsigned pattern,
                        unsigned bytes)
        : destination_(destination), source_(source), pattern_(pattern), left_(bytes) {}
    unsigned Source() const { return source_; }
    unsigned Remaining() const { return left_; }

    template <bool Copy>
    void* Transfer() {
        if ((destination_ & 3u) != 0) {
            Head<unsigned char, Copy>(1u);
            Head<Half, Copy>(2u);
            Head<Word, Copy>(4u);
        }
        left_ -= 32u;
        while (SignedLeft() >= 0) {
            // Fill decrements before the stores, copy after the eight transfers.
            if constexpr (!Copy) left_ -= 32u;
            for (unsigned offset = 0; offset != 32u; offset += 4u) {
                Emit<Word, Copy>(offset);
            }
            Advance<Copy>(32u);
            if constexpr (Copy) left_ -= 32u;
        }
        left_ += 24u;
        while (SignedLeft() >= 0) {
            Emit<Word, Copy>(0u);
            Emit<Word, Copy>(4u);
            Advance<Copy>(8u);
            left_ -= 8u;
        }
        left_ += 8u;
        if (left_ != 0) {
            Tail<Word, Copy>();
            Tail<Half, Copy>();
            Tail<unsigned char, Copy>();
        }
        return reinterpret_cast<void*>(destination_);
    }

private:
    int SignedLeft() const { return std::bit_cast<int>(left_); }

    template <class Cell, bool Copy>
    void Emit(unsigned offset) {
        const Cell value = [this, offset] {
            if constexpr (Copy) {
                return *reinterpret_cast<const volatile Cell*>(source_ + offset);
            } else {
                return static_cast<Cell>(pattern_);
            }
        }();
        *reinterpret_cast<volatile Cell*>(destination_ + offset) = value;
    }

    template <bool Copy>
    void Advance(unsigned bytes) {
        if constexpr (Copy) source_ += bytes;
        destination_ += bytes;
    }

    template <class Cell, bool Copy>
    void Head(unsigned bit) {
        if ((destination_ & bit) != 0 && SignedLeft() >= int(sizeof(Cell))) {
            Emit<Cell, Copy>(0u);
            Advance<Copy>(sizeof(Cell));
            left_ -= sizeof(Cell);
        }
    }

    template <class Cell, bool Copy>
    void Tail() {
        if (left_ >= sizeof(Cell)) {
            Emit<Cell, Copy>(0u);
            Advance<Copy>(sizeof(Cell));
            left_ -= sizeof(Cell);
        }
    }

    unsigned destination_;
    unsigned source_;
    unsigned pattern_;
    unsigned left_;
};

void PublishPair(BlockFillOperation* fill, BlockCopyOperation* copy) {
    auto& pair = SelectedBlockTransfers();
    pair.fill = fill;
    pair.copy = copy;
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void PlatformBlockTransfers::SelectIncoming(const volatile unsigned char* features) {
    if ((features[3] & 2u) != 0) {
        PublishPair(&FillSse_7f1791, &CopySse_7f1685);
    } else if ((features[2] & 0x40u) != 0) {
        PublishPair(&FillStreamMmx_7f15d1, &CopyStreamMmx_7f143b);
    } else if ((features[2] & 0x80u) != 0) {
        PublishPair(&FillMmx_7f1387, &CopyMmx_7f129d);
    } else {
        PublishPair(&FillScalar, &CopyScalar);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void* PlatformBlockTransfers::CopyRun(unsigned destination, unsigned source,
                                      unsigned bytes, volatile unsigned* reply) {
    BlockTransferCursor cursor(destination, source, 0u, bytes);
    void* const end = cursor.Transfer<true>();
    reply[0] = cursor.Source();
    reply[1] = cursor.Remaining();
    return end;
}

__attribute__((noipa, force_align_arg_pointer))
void* PlatformBlockTransfers::FillRun(unsigned destination, unsigned pattern,
                                      unsigned bytes, volatile unsigned* reply) {
    BlockTransferCursor cursor(destination, 0u, pattern, bytes);
    void* const end = cursor.Transfer<false>();
    reply[0] = pattern;
    reply[1] = cursor.Remaining();
    return end;
}

// S-4 is the native saved EBP cell; the EAX snapshot below the gap is private.
// The selector borrows the original feature bytes at S+4 and leaves EAX intact.
__attribute__((naked, noipa))
void PlatformBlockTransfers::SelectFeatures(unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "mov %%eax,0(%%esp)\n\t"
        "mov %%ecx,4(%%esp)\n\t"
        "mov %%edx,8(%%esp)\n\t"
        "lea 8(%%ebp),%%edx\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[select]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "mov 0(%%esp),%%eax\n\t"
        "mov 4(%%esp),%%ecx\n\t"
        "mov 8(%%esp),%%edx\n\t"
        "add $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset -96\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [select] "i"(&SelectIncoming) : "eax", "ecx", "edx", "memory");
}

// Load all three original cells before publishing saved EBX at S-4. The helper
// uses a separate packet below the gap and returns before the late actual POP.
__attribute__((naked, noipa))
void* PlatformBlockTransfers::CopyScalar(void*, const void*, unsigned) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "mov 8(%%esp),%%edx\n\t"
        "mov 12(%%esp),%%ecx\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "push %%esp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[copy]\n\t"
        "add $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "mov 0(%%esp),%%edx\n\t"
        "mov 4(%%esp),%%ecx\n\t"
        "add $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset -96\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "ret\n\t"
        : : [copy] "i"(&CopyRun) : "eax", "ecx", "edx", "memory");
}

// Native fill has no saved-register cell; private helper storage stays below
// the gap, leaving the original adjacent S-4 word untouched by the boundary.
__attribute__((naked, noipa))
void* PlatformBlockTransfers::FillScalar(void*, unsigned, unsigned) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "mov 8(%%esp),%%edx\n\t"
        "mov 12(%%esp),%%ecx\n\t"
        "sub $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "push %%esp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[fill]\n\t"
        "add $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "mov 0(%%esp),%%edx\n\t"
        "mov 4(%%esp),%%ecx\n\t"
        "add $96,%%esp\n\t"
        ".cfi_adjust_cfa_offset -96\n\t"
        "ret\n\t"
        : : [fill] "i"(&FillRun) : "eax", "ecx", "edx", "memory");
}

__attribute__((naked, noipa))
void* PlatformBlockTransfers::Copy(void*, const void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "jmp *" NFS_ASM_AT(platformBlockTransferPair, +0x4, 0x00907fac) "\n\t"
        : : : "memory");
}

__attribute__((naked, noipa))
void* PlatformBlockTransfers::Fill(void*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "jmp *" NFS_ASM_AT(platformBlockTransferPair, +0x0, 0x00907fa8) "\n\t"
        : : : "memory");
}

__attribute__((naked, noipa))
void* PlatformBlockTransfers::Clear(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t"
        "push 12(%%ebp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push 8(%%ebp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call *" NFS_ASM_AT(platformBlockTransferPair, +0x0, 0x00907fa8) "\n\t"
        "add $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "pop %%ebp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::memory
