#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kRecordArena = 0x130;
constexpr unsigned kBucketCapacity = 0x88;
constexpr unsigned kBucketUsed = 0x8c;
constexpr unsigned kBucketStride = 8;
constexpr unsigned kWriteLimit = 0x80;
constexpr unsigned kWriteUsed = 0x84;
constexpr unsigned kWriteBuffer = 0x12c;
constexpr unsigned kBindingUsed = 0xec;
constexpr unsigned kBindingArena = 0x134;
constexpr unsigned kLinkUsed = 0xf0;
constexpr unsigned kLinkArena = 0x138;
constexpr unsigned kGroup = 0x3c;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

// The raw intern entry has a path-dependent ECX reply. An internal integer
// pair carries EAX and that ECX word without changing the public pointer API.
using InternReply = unsigned long long;
InternReply PackInternReply(unsigned record, unsigned ecx) {
    return (static_cast<InternReply>(ecx) << 32) | record;
}

class InputWordEmission {
public:
    InputWordEmission(unsigned owner, volatile unsigned* incoming)
        : owner_(owner), incoming_(incoming) {}

    bool Begin(unsigned firstWordOffset, bool checkRoom) {
        unsigned heldCursor = 0;
        if (checkRoom) {
            heldCursor = Field(owner_, kWriteUsed);
            const unsigned limit = Field(owner_, kWriteLimit);
            if (heldCursor == limit) return false;
        }
        description_ = incoming_[0];
        total_ = Field<unsigned char>(description_, 6) & 0x1fu;
        if (total_ == 0) return false;
        const unsigned buffer = Field(owner_, kWriteBuffer);
        if (!checkRoom) heldCursor = Field(owner_, kWriteUsed);
        start_ = buffer + heldCursor * 4u;
        source_ = description_ + firstWordOffset;
        return true;
    }

    void EmitNextWord() {
        const unsigned word = Field(source_);
        const unsigned kind = Field<unsigned char>(description_, 2);
        const unsigned which = (word >> 16) & 0xffu;
        source_ += 4u;
        if (which == kind) {
            EmitOwnKind(word);
        } else {
            EmitForeignKind(word, which);
        }
        ++index_;
    }

    bool HasNextWord() const { return Signed(index_) < Signed(total_); }

    unsigned PublishWrittenCount() {
        const unsigned prior = Field(description_, 4);
        Field(description_, 4) = (prior & 0x00ffffffu) | (written_ << 24);
        const unsigned cursor = Field(owner_, kWriteUsed);
        Field(owner_, kWriteUsed) = cursor + written_;
        return start_;
    }

private:
    void EmitOwnKind(unsigned word) {
        // Earlier output stores can alias the genuine incoming tag word.
        const unsigned tag = incoming_[1];
        const unsigned cursor = Field(owner_, kWriteUsed);
        const unsigned packed = (tag << 11) | word;
        const unsigned buffer = Field(owner_, kWriteBuffer);
        Field(buffer + (cursor + index_) * 4u) = packed;
        ++written_;
    }

    void EmitForeignKind(unsigned word, unsigned which) {
        const unsigned countOffset = 4u + which * 4u;
        if (Signed(Field(owner_, countOffset)) <= 0) return;
        unsigned repeat = 0;
        do {
            const unsigned cursor = Field(owner_, kWriteUsed);
            const unsigned destination = cursor + repeat + index_;
            const unsigned buffer = Field(owner_, kWriteBuffer);
            Field(buffer + destination * 4u) = (repeat << 11) | word;
            const unsigned bound = Field(owner_, countOffset);
            ++written_;
            ++repeat;
            if (Signed(repeat) >= Signed(bound)) break;
        } while (true);
        // Native restores its description register from original S+4 only
        // after a positive foreign-kind expansion; the source cursor is held.
        description_ = incoming_[0];
    }

    unsigned owner_;
    volatile unsigned* incoming_;
    unsigned description_ = 0;
    unsigned source_ = 0;
    unsigned total_ = 0;
    unsigned index_ = 0;
    unsigned written_ = 0;
    unsigned start_ = 0;
};

void BindFirstRecord(unsigned owner, unsigned output, unsigned source,
                         unsigned search, unsigned extra) {
    if (search == 0) {
        const unsigned used = Field(owner, kBindingUsed);
        const unsigned arena = Field(owner, kBindingArena);
        Field(output) = arena + used * 16u;
        // The output publication can alias the used count.
        Field(owner, kBindingUsed) = Field(owner, kBindingUsed) + 1u;
        return;
    }

    const unsigned word = Field(source);
    const unsigned group = Field(owner, kGroup);
    const unsigned key = ((word >> 16) & 0xe000u) | (group << 8) |
                         (word & 0x0fff0000u) | extra;
    if (Signed(Field(owner, kBindingUsed)) <= 0) return;
    unsigned offset = 0;
    unsigned index = 0;
    do {
        const unsigned arena = Field(owner, kBindingArena);
        const unsigned candidate = Field(arena + offset, 4);
        if (candidate == key) Field(output) = arena + offset;
        const unsigned bound = Field(owner, kBindingUsed);
        ++index;
        offset += 16u;
        if (Signed(index) >= Signed(bound)) break;
    } while (true);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
InternReply NFS_THISCALL InternInputRecordIncoming(
    NFSMixMap* self, volatile unsigned* incoming) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned arena = Field(owner, kRecordArena);
    if (arena == 0) return PackInternReply(0, owner);
    const unsigned keyPointer = incoming[0];
    const unsigned value = Field(keyPointer);
    const unsigned bucket = (value >> 24) & 0xfu;
    unsigned ahead = 0;
    for (unsigned index = 0; index != bucket; ++index)
        ahead += Field(owner, kBucketCapacity + index * kBucketStride);
    const unsigned countOffset = kBucketUsed + bucket * kBucketStride;
    const unsigned heldCount = Field(owner, countOffset);
    unsigned record = arena + ahead * 16u;
    if (Signed(heldCount) > 0) {
        unsigned index = 0;
        do {
            if (Field(record) == value) return PackInternReply(record, owner);
            record += 16u;
            ++index;
            if (Signed(index) >= Signed(Field(owner, countOffset))) break;
        } while (true);
    }
    Field(owner, countOffset) = heldCount + 1u;
    const unsigned freshKeyPointer = incoming[0];
    const unsigned freshKey = Field(freshKeyPointer);
    Field(record) = freshKey;
    Field(record, 4) = 0;
    Field(record, 8) = 0;
    Field(record, 0x0c) = 0x7fff;
    return PackInternReply(record, freshKeyPointer);
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL EmitNoteInputsIncoming(NFSMixMap* self, volatile unsigned* incoming) {
    InputWordEmission emission(reinterpret_cast<unsigned>(self), incoming);
    if (!emission.Begin(8, false)) return nullptr;
    do { emission.EmitNextWord(); } while (emission.HasNextWord());
    return reinterpret_cast<void*>(emission.PublishWrittenCount());
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL EmitRecordInputsIncoming(NFSMixMap* self, volatile unsigned* incoming) {
    InputWordEmission emission(reinterpret_cast<unsigned>(self), incoming);
    if (!emission.Begin(0x18, true)) return nullptr;
    do { emission.EmitNextWord(); } while (emission.HasNextWord());
    return reinterpret_cast<void*>(emission.PublishWrittenCount());
}

void* NFS_THISCALL NFSMixMap::InternInputRecord(
    NFSMixMap* self, const volatile unsigned* key) {
    volatile unsigned incoming[1] = {reinterpret_cast<unsigned>(key)};
    return reinterpret_cast<void*>(static_cast<unsigned>(InternInputRecordIncoming(self, incoming)));
}
void* NFS_THISCALL NFSMixMap::EmitNoteInputWords(
    NFSMixMap* self, void* description, unsigned tag) {
    volatile unsigned incoming[2] = {reinterpret_cast<unsigned>(description), tag};
    return EmitNoteInputsIncoming(self, incoming);
}
void* NFS_THISCALL NFSMixMap::EmitRecordInputWords(
    NFSMixMap* self, void* description, unsigned tag) {
    volatile unsigned incoming[2] = {reinterpret_cast<unsigned>(description), tag};
    return EmitRecordInputsIncoming(self, incoming);
}
__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL NFSMixMap::BindInputRecords(
    NFSMixMap* self, void** out, const unsigned* source,
    unsigned search, unsigned extra) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned output = reinterpret_cast<unsigned>(out);
    BindFirstRecord(owner, output, reinterpret_cast<unsigned>(source), search, extra);
    const unsigned used = Field(owner, kLinkUsed);
    const unsigned arena = Field(owner, kLinkArena);
    const unsigned record = arena + used * 12u;
    Field(output, 4) = record;
    Field(owner, kLinkUsed) = Field(owner, kLinkUsed) + 1u;
    return reinterpret_cast<void*>(record);
}

__attribute__((naked)) void* NFS_THISCALL InternRecordEntry(NFSMixMap*, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tmov %%edx,%%ecx\n\tret $4"
                 :: "i"(&InternInputRecordIncoming));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL EmitNoteRecordsEntry(NFSMixMap*, void*, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset 1,0\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $8"
                 :: "i"(&EmitNoteInputsIncoming));
    __builtin_unreachable();
}
__attribute__((naked)) void* NFS_THISCALL EmitRecordWordsEntry(NFSMixMap*, void*, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset 1,0\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $8"
                 :: "i"(&EmitRecordInputsIncoming));
    __builtin_unreachable();
}
__attribute__((naked)) void* NFS_THISCALL BindInputRecordsEntry(
    NFSMixMap*, void**, const unsigned*, unsigned, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_rel_offset 1,0\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -16\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $16"
                 :: "i"(&NFSMixMap::BindInputRecords));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e2c30, nfs::audio::InternRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004e2c30, nfs::audio::InternRecordEntry);
NFS_BIND_CODE(0x004e2cc0, nfs::audio::EmitNoteRecordsEntry);
NFS_DIAGNOSTIC_CODE(0x004e2cc0, nfs::audio::EmitNoteRecordsEntry);
NFS_BIND_CODE(0x004e2de0, nfs::audio::EmitRecordWordsEntry);
NFS_DIAGNOSTIC_CODE(0x004e2de0, nfs::audio::EmitRecordWordsEntry);
NFS_BIND_CODE(0x004e2f40, nfs::audio::BindInputRecordsEntry);
NFS_DIAGNOSTIC_CODE(0x004e2f40, nfs::audio::BindInputRecordsEntry);
