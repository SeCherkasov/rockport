#include "game/net/documents/web_offer_control_text.h"
#include "game/net/legacy/cweboffer.h"
#include "game/time/clock.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_token_expander.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/http/http_request.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int MergeFields_83c650(char* line, int room, const char* text);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// StartRequest, EA library unit 24.

// Large network bodies, wave 4.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0084BCB0 -- the millisecond clock, cdecl, no arguments.
// 0x008421C0 -- finds a marker in the reply text, cdecl (parser, text, key).
// 0x0083A670 -- the value of `name` in a field text, cdecl.
// 0x0083A850 -- the value of `head` numbered `index`, cdecl.
// 0x0083B210 -- copies a value (or the fallback), cdecl; > 0 when copied.
// 0x0083ABC0 -- ParseInt, cdecl (text, fallback).
using StartParseFn = int(const char* text, int fallback);
// 0x0083C650 -- merges field text into a line, cdecl (line, room, text).
using StartMergeFn = int(char* line, int room, const char* text);
// 0x0083A980 -- puts an integer field, cdecl (line, room, name, value).
using StartPutIntegerFn = int (char* line, int room, const char* name,
                               int value);
// 0x0083C880 -- puts a string field, cdecl (line, room, name, value).
using StartPutStringFn = int(char* line, int room, const char* name,
                              const char* value);
// 0x007C97C0 -- strchr, cdecl.

namespace {

// Drops the reply (first byte of the text at +0x0) and its length +0x1210.
void Drop_842e20(void* context) {
    *At<char*>(context, 0x0) = 0;
    At<int>(context, 0x1210) = 0;
}

}  // namespace

// 0x00842E20, 1125 bytes. Starts the request an "http" reply asks for:
// the text after "$last" is its field list (+0x210, 0x1000 bytes), merged
// with the context's own fields (+0x10C) and MAXLEN, the "INCL" section
// between its marker and "$tail", and every "PARMn" = "section.name"
// looked up in the reply. The URL comes from URL, then URL-GET, then
// URL-POST; TIME (default 10, 2..60 s) and DISP (default 3, 0..60 s) set
// the deadlines at +0x1234 and +0x1238. With URL-GET the stream at
// +0x1224 opens a GET, else a POST of the field list. State +0x123C: 5
// while building, 1 with URL-FAKE, 2 once sent; a reply that is not
// "http", shorter than 0x100 after "$last", without a URL or refused by
// the stream is dropped. cdecl, one word, bare `ret`; the /GS cookie of
// the original (0x00906980) is not reproduced.
void StartRequest_842e20(void* context) {
    if (At<unsigned>(context, 0x20c) != 0x68747470u) {
        Drop_842e20(context);
        return;
    }
    At<int>(context, 0x123c) = 5;
    At<unsigned>(context, 0x1238) =
        ::nfs::time::TickCount() + 3000u;
    At<unsigned>(context, 0x1234) =
        ::nfs::time::TickCount() + 1000u;
    const unsigned last =
        reinterpret_cast<unsigned>(::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(context), At<char*>(context, 0x0), ::nfs::net::WebOfferLast())) +
        1u;
    At<char*>(context, 0x1228) = reinterpret_cast<char*>(last);
    const int length = static_cast<int>(
        At<unsigned>(context, 0x4) - last +
        reinterpret_cast<unsigned>(At<char*>(context, 0x0)) - 1u);
    At<int>(context, 0x122c) = length;
    At<int>(context, 0x1230) = 0;
    if (length < 0x100) {
        Drop_842e20(context);
        return;
    }

    char* const fields = &At<char>(context, 0x210);
    if (::nfs::Named<StartParseFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(fields,
                                                     Text(NFS_AT(rdata_008C6B9C))),
            0) > 0) {
        At<int>(context, 0x123c) = 1;
        return;
    }
    *At<char*>(context, 0x1228) = 0;
    ::nfs::Named<StartMergeFn>(&::nfs::net::MergeFields_83c650)(fields, 0x1000,
                                            &At<char>(context, 0x10c));
    ::nfs::net::ParameterTextEditor::PutInteger(
        fields, 0x1000, Text(NFS_AT(rdata_008C6B94)), At<int>(context, 0x122c));

    // 0x0083B210 writes at most its capacity.
    char name[0x40];
    char url[0x100];
    char value[0x100];
    static_assert(sizeof name == 0x40 && sizeof url == 0x100 &&
                  sizeof value == 0x100);

    if (::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(fields,
                                                     Text(NFS_AT(rdata_008C6B8C))),
            name, 0x40, Text(NFS_AT(sharedZeroSentinel))) > 0) {
        char* const section = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(context), At<char*>(context, 0x0), name);
        char* const tail = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(context), section, Text(NFS_AT(rdata_008C6A48)));
        if (section != nullptr && tail != nullptr) {
            *tail = 0;
            ::nfs::Named<StartMergeFn>(&::nfs::net::MergeFields_83c650)(
                fields, 0x1000, section + ::nfs::TextLength(name) + 2);
            *tail = '%';
        }
    }

    int index = 1;
    while (::nfs::net::ParameterValueReader::Read(
               ::nfs::net::ParameterLookup::FindNumbered(
                   fields, Text(NFS_AT(rdata_008B6CE0)), index),
               name, 0x40, Text(NFS_AT(sharedZeroSentinel))) > 0) {
        char* const dot = ::nfs::str::bytes::Find(name,
                                                                     '.');
        if (dot == nullptr) {
            break;
        }
        *dot = 0;
        char* const section = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(context), At<char*>(context, 0x0), name);
        if (section != nullptr) {
            ::nfs::net::ParameterValueReader::Read(
                ::nfs::net::ParameterLookup::Find(
                    section + ::nfs::TextLength(name) + 2, dot + 1),
                value, 0x100, Text(NFS_AT(sharedZeroSentinel)));
            // The dot comes back only here (0x00843095): a section that
            // is not found leaves the name cut, as the original does.
            *dot = '.';
            ::nfs::net::PutEscapedParameter(fields, 0x1000,
                                                         name, value);
        }
        ++index;
    }

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008C6B80, 0x8))),
        url, 0x100, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008C6B80))),
        url, 0x100, url);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008C6B74))),
        url, 0x100, url);
    if (url[0] == 0) {
        Drop_842e20(context);
        return;
    }

    int wait = ::nfs::Named<StartParseFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008B6D00))),
        10);
    if (wait < 2) {
        wait = 2;
    } else if (wait > 60) {
        wait = 60;
    }
    At<unsigned>(context, 0x1234) =
        ::nfs::time::TickCount() +
        static_cast<unsigned>(wait * 1000);
    int hold = ::nfs::Named<StartParseFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008C6B6C))),
        3);
    if (hold < 0) {
        hold = 0;
    } else if (hold > 60) {
        hold = 60;
    }
    At<unsigned>(context, 0x1238) =
        ::nfs::time::TickCount() +
        static_cast<unsigned>(hold * 1000);

    ::nfs::net::ParameterTokenExpander::Expand(url, 0x100, fields);
    const char* const get =
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008C6B80)));
    void* const stream = At<void*>(context, 0x1224);
    int started;
    if (get == nullptr) {
        started = ::nfs::net::HttpRequest::Send(stream, url, fields,
                                                          -1, 0);
    } else {
        started = ::nfs::net::HttpRequest::Open(stream, url, 0);
    }
    if (started < 0) {
        Drop_842e20(context);
        return;
    }
    At<int>(context, 0x123c) = 2;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842e20, nfs::net::StartRequest_842e20);
NFS_DIAGNOSTIC_CODE(0x00842e20, nfs::net::StartRequest_842e20);
