#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"
#include <cstddef>
namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));
struct __attribute__((may_alias)) RelativeBlock {
    unsigned char unk_00[6];
    volatile unsigned short count;
};
struct __attribute__((may_alias)) RecordPrefix {
    unsigned char unk_00[2];
    volatile unsigned char firstShape;
    unsigned char unk_03;
    volatile unsigned char secondShape;
};
static_assert(offsetof(RelativeBlock, count) == 6);
static_assert(offsetof(RecordPrefix, secondShape) == 4);
}
void* MessageBankLayout::RelativeEntry(void* block, int index) {
    const unsigned base = reinterpret_cast<unsigned>(block);
    const int count = static_cast<RelativeBlock*>(block)->count;
    if (index >= count) return nullptr; // Negative indices intentionally pass.
    const unsigned slot = base + 0x14u + static_cast<unsigned>(index) * 4u;
    const unsigned offset = *reinterpret_cast<volatile Word*>(slot);
    return offset == 0 ? nullptr : reinterpret_cast<void*>(slot + offset);
}
void* MessageBankLayout::RecordTail(const void* record) {
    const auto& prefix = *static_cast<const RecordPrefix*>(record);
    const unsigned first = prefix.firstShape;
    const unsigned second = prefix.secondShape;
    const unsigned firstBytes = ((first >> 2) + 3u) & ~3u;
    const unsigned secondBytes = (second * 4u + 3u) & ~3u;
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(record) + firstBytes + secondBytes + 8u);
}
}
NFS_BIND_CODE(0x00823e2d, nfs::audio::MessageBankLayout::RelativeEntry);
NFS_DIAGNOSTIC_CODE(0x00823e2d, nfs::audio::MessageBankLayout::RelativeEntry);
NFS_BIND_CODE(0x00832f5b, nfs::audio::MessageBankLayout::RecordTail);
NFS_DIAGNOSTIC_CODE(0x00832f5b, nfs::audio::MessageBankLayout::RecordTail);
