#include "game/runtime/diagnostics/codeine_record_stream.h"
#include "core/hook.h"

namespace nfs::runtime {
unsigned NFS_THISCALL CodeineRecordStream::ReadBits(
    const CodeineRecordStream* self, int offset, int count) {
    const auto* cursor = reinterpret_cast<const unsigned char*>(self) + offset / 8;
    unsigned bit = static_cast<unsigned>(offset) & 7u;
    unsigned result = 0;
    for (int index = 0; index < count; ++index) {
        const unsigned value = (*cursor >> bit) & 1u;
        result |= value << (static_cast<unsigned>(index) & 31u);
        bit = (bit + 1u) & 7u;
        if (bit == 0) ++cursor;
    }
    return result;
}

// Keep the retail entry's local clear instead of synthesizing a CRT call.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
unsigned NFS_THISCALL CodeineRecordStream::Initialize(
    CodeineRecordStream* self, unsigned totalBytes, unsigned slots, unsigned live) {
    const unsigned payload = slots * 36u + 48u;
    self->payloadOffset = payload;
    self->writeBit = payload << 3;
    self->storageBytes = totalBytes;
    self->slotCount = slots;
    self->live = live;
    self->unk_04 = 0;
    self->readBit = 0;
    self->promisedFields = 0;
    self->fieldsRead = 0;
    self->shortRead = 0;
    self->magic = 0x12345678u;
    const unsigned span = totalBytes - 0x30u;
    auto* out = reinterpret_cast<unsigned char*>(self) + 0x30;
    for (unsigned words = span >> 2; words != 0; --words) {
        *reinterpret_cast<unsigned*>(out) = 0;
        out += 4;
    }
    for (unsigned rest = span & 3u; rest != 0; --rest) *out++ = 0;
    self->unk_2c = 0;
    return 0;
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x006526b0, nfs::runtime::CodeineRecordStream::ReadBits);
NFS_DIAGNOSTIC_CODE(0x006526b0, nfs::runtime::CodeineRecordStream::ReadBits);
NFS_BIND_CODE(0x00652700, nfs::runtime::CodeineRecordStream::Initialize);
NFS_DIAGNOSTIC_CODE(0x00652700, nfs::runtime::CodeineRecordStream::Initialize);
