#include "game/init/build_locale_data.h"
#include "game/net/original_data/presence_text_records.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/net/rooms/membership_records.h"
#include "game/string/formatting/formatter.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int ParseInt(const char* text, int fallback);
}
namespace nfs::sweep49 {
void ReadService_845a40(void* out, const char* text);
}

namespace nfs::net {
namespace {
// Retain the original field-name addresses passed to the parameter reader.
const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}
using ReadNumberFn = int(const char*, int);
using SplitFn = void(void*, int);
using FinishFn = void(void*, const char*);
} // namespace

void RoomMemberRecord::Read(RoomMemberRecord* record, const char* text) {
    ::nfs::FillBlock(record, 0u, 0xa0);
    record->identifier =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6FE0, 0x8))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6F04, 0x8))),
        &record->name[0], 0x10, Text(NFS_AT(sharedZeroSentinel)));
    record->flags = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B7100, 0xc))), 0);
    record->unk_18 =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, ::nfs::video::RoomFieldG()), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, ::nfs::video::RoomFieldX()),
        &record->unk_1c[0], 0x84, Text(NFS_AT(sharedZeroSentinel)));
}

void LobbyMemberRecord::Read(LobbyMemberRecord* record, const char* line) {
    ::nfs::FillWords(record, 0u, 0x91u);
    ReadIdentityAndDetails(record, line);
    ReadRooms(record, line);
    ReadRankAndService(record, line);
}

void LobbyMemberRecord::ReadIdentityAndDetails(
    LobbyMemberRecord* record, const char* line) {
    record->identifier = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6FE0, 0x8))), 0);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6F04, 0x8))),
        &record->name[0], 0x10, Text(NFS_AT(sharedZeroSentinel)));

    record->flags = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B7100, 0xc))), 0);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(presencePKey))),
        &record->unk_18[0], 8, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(presenceSKey))),
        &record->unk_28[0], 0x84, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, ::nfs::video::RoomFieldX()),
        &record->unk_ac[0], 0x84, Text(NFS_AT(sharedZeroSentinel)));

    record->unk_130 = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, ::nfs::video::RoomFieldG()), 0);

    record->unk_134 = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0x1c))), 0);

    ::nfs::CodeAt<SplitFn>(0x00845b90u)(
        &record->unk_138,
        ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0x18))),
            0));

    record->unk_13c = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0x14))), 0);

    record->unk_140 = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0x10))), 0);

    record->unk_24 = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(singleLetterR))), 0);
}

void LobbyMemberRecord::ReadRooms(LobbyMemberRecord* record, const char* line) {
    // Native 845D96 forwards the current ordinal; it advances at 845DBC.
    for (unsigned room = 0; room < 4; ++room) {
        char* const place = &record->rooms[room][0];
        str::EscapedFields(
            ParameterLookup::Find(line, init::BuildLocale().regionUs), ',').Read(
            static_cast<int>(room), place, 0x24, Text(NFS_AT(sharedZeroSentinel)));
        if (*place == 0) {
            break;
        }
    }
}

void LobbyMemberRecord::ReadRankAndService(
    LobbyMemberRecord* record, const char* line) {
    record->unk_1d4 = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0xc))), 0);

    const int rank = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6DC4, 0x8))), 0);
    record->rank = rank;
    ::nfs::str::format::PrintfFormatter::PrintBuffer(&record->rankText[0],
                                         Text(NFS_AT(rdata_008C6DC4)), rank);

    record->unk_224 = ::nfs::str::ReadEscapedQuad(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D94, 0x10))), 0);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D94, 0x2c))),
        &record->unk_228[0], 0x14, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D94, 0x28))),
        &record->unk_23c[0], 8, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::Named<FinishFn>(&::nfs::sweep49::ReadService_845a40)(record, line);
}

} // namespace nfs::net

NFS_BIND_CODE(0x00845ad0, nfs::net::RoomMemberRecord::Read);
NFS_DIAGNOSTIC_CODE(0x00845ad0, nfs::net::RoomMemberRecord::Read);
NFS_BIND_CODE(0x00845bf0, nfs::net::LobbyMemberRecord::Read);
NFS_DIAGNOSTIC_CODE(0x00845bf0, nfs::net::LobbyMemberRecord::Read);
