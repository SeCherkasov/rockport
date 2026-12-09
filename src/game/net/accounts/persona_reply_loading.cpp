#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/accounts/personarecord.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int ParseInt(const char* text, int fallback); }
namespace nfs::straight { void NFS_THISCALL ZeroHeader_78e7d0(void* self); }
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
namespace {
using ClearFn = void NFS_THISCALL(void*);
using UnpackFn = int(const char* text, void* buffer, int size, const char* format);
using NumberFn = int(const char* field, int fallback);

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* ReplyField(const char* text, unsigned name) {
    return ParameterLookup::Find(text, reinterpret_cast<const char*>(name));
}

void UnpackReplyBlock(const char* text, unsigned name, void* out) {
    ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(
        ReplyField(text, name), static_cast<char*>(out), 0xb0,
        reinterpret_cast<const char*>(NFS_AT(longListFilterFormat)));
}
} // namespace

// 791E50: the middle block intentionally survives this partial reset.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PersonaRecord::ResetReply(PersonaRecord* record) {
    record->field_00 = 0;
    record->field_220 = 0;
    ::nfs::Named<ClearFn>(&::nfs::straight::ZeroHeader_78e7d0)(&record->field_10);
    ::nfs::Named<ClearFn>(&::nfs::straight::ZeroHeader_78e7d0)(&record->field_170);
}

void PersonaRecord::ReadReplyName(const char* text) {
    ParameterValueReader::Read(
        ReplyField(text, NFS_AT(rdata_008B6D40)), reinterpret_cast<char*>(this), 0x10,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
}

void PersonaRecord::ReadReplyStatistics(const char* text) {
    UnpackReplyBlock(text, NFS_AT(rdata_008B6D8C), &field_10);
    UnpackReplyBlock(text, NFS_AT(rdata_008B6D84), &field_c0);
    UnpackReplyBlock(text, NFS_AT(rdata_008B6D7C), &field_170);
}

void PersonaRecord::ReadReplyGameCount(const char* text) {
    At<int>(&field_220, 0u) = ::nfs::Named<NumberFn>(&::nfs::str::ParseInt)(
        ReplyField(text, NFS_AT(rdata_008B6D74)), 0);
}

// 7939E0: reject an empty reply before touching the existing record. The text
// remains borrowed across all field lookups and synchronous provider calls.
__attribute__((force_align_arg_pointer))
int NFS_THISCALL PersonaRecord::LoadReply(PersonaRecord* record, const char* text) {
    if (text == nullptr || *text == '\0') {
        return -1;
    }
    ResetReply(record);
    record->ReadReplyName(text);
    record->ReadReplyStatistics(text);
    record->ReadReplyGameCount(text);
    return 0;
}
} // namespace nfs::net

NFS_BIND_CODE(0x00791e50, nfs::net::PersonaRecord::ResetReply);
NFS_DIAGNOSTIC_CODE(0x00791e50, nfs::net::PersonaRecord::ResetReply);
NFS_BIND_CODE(0x007939e0, nfs::net::PersonaRecord::LoadReply);
NFS_DIAGNOSTIC_CODE(0x007939e0, nfs::net::PersonaRecord::LoadReply);
