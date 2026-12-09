#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/utf8_byte_mapping.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int SetName_8485f0(void* self, const char* text);
}  // namespace nfs::net



// A document parser the game links in whole, from 0x00835A90 upward: an
// element stack of at most sixteen slots at +0x18 with its depth at +0x58, an
// attribute list at +0x0C reached through the two accessors we already have,
// and a row of entry points that look the same because they are one dispatch
// table's worth of handlers. Several of them take more arguments than they
// read; they are a callback family and are cdecl, so the unread tail costs
// nothing and is not declared.
//
// It is the online side that feeds this: every caller that carries a string of
// its own is one of the OLX_ and OL_ screens, and the element names the
// handlers answer to are the tags of the EA online protocol.
//
// The threading layer that shares this run of the image is thread/sync.cpp:
// the two are neighbours in the layout and nothing else.

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
int Field18_83e390(const void* self);
unsigned Retain_83e460(void* self, int raise);
}  // namespace nfs::net

// Two of the neighbours are template shapes rather than plain functions. The
// declarations below are the definitions' heads copied word for word; the
// specialisations themselves are emitted by the files that register them --
// leafshapes.cpp and shapes7.cpp -- because taking their address in
// NFS_BIND_CODE instantiates them there.
namespace nfs::leaf {
template <unsigned Off>
void StoreInto(void* object, unsigned value);
}  // namespace nfs::leaf

namespace nfs::shape9 {
template <unsigned Field, unsigned Value>
void* StoreConstInFirst(void* a);
}  // namespace nfs::shape9

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The literals the image carries. Read through their addresses so that the
// addresses are what end up in the instructions, as they are in the original.
inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}


}  // namespace

// ------------------------------------------------------------------- parser

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x008367D0. Make a list five wide and five deep and take a reference on it.
void* Create_8367d0() {
    void* const list = ::nfs::net::FilteredList::Create(5, 5, 0);
    nfs::net::Retain_83e460(list, 1);
    return list;
}

// 0x00836800. Whether the list still holds anything: the count is signed and
// the test is setg, so a negative count answers no as an empty one does.
int NotEmpty_836800(void* list) {
    return ::nfs::net::FilteredList::Refresh(static_cast<::nfs::net::FilteredList*>(list)) > 0 ? 1 : 0;
}

// 0x008368C0. The size of the collection at +0x8CC of [self+0x08], or zero
// when there is no collection. The accessor is called twice, once to test and
// once to hand over, exactly as the original calls it.
unsigned Size_8368c0(void* self) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return 0;
    }
    return nfs::net::Field18_83e390(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// 0x00836EF0. Fold a settings record into the parser: every word that is not
// -1 is stored, each in its own field. The one at +0xA8 is capped -- above 200
// it is refused rather than clamped. Two of the arguments are switches rather
// than values: the second asks for the object at +0x08 to be marked, the tenth
// raises the word at +0xBC. The eighth argument is read by nobody.
void Apply_836ef0(void* parser, int mark, int at_ac, int at_b0, int at_90,
                  int at_94, int at_9c, int, int at_a8, int raise_bc,
                  int at_b4) {
    if (at_ac != -1) {
        At<int>(parser, 0xac) = at_ac;
    }
    if (at_b0 != -1) {
        At<int>(parser, 0xb0) = at_b0;
    }
    if (at_90 != -1) {
        At<int>(parser, 0x90) = at_90;
    }
    if (at_94 != -1) {
        At<int>(parser, 0x94) = at_94;
    }
    if (at_9c != -1) {
        At<int>(parser, 0x9c) = at_9c;
    }
    if (at_a8 != -1 && at_a8 <= 0xc8) {
        At<int>(parser, 0xa8) = at_a8;
    }
    if (mark == 1) {
        nfs::shape9::StoreConstInFirst<0x4d8u, 0x1u>(At<void*>(parser, 0x8));
    }
    if (raise_bc == 1) {
        At<int>(parser, 0xbc) = 1;
    }
    if (at_b4 != -1) {
        At<int>(parser, 0xb4) = at_b4;
    }
}

// 0x00836FA0. Hand the request on to 0x008477D0 with both of its trailing
// switches set. A null parser is refused with -8 before anything is read.
int Submit_836fa0(void* parser, void* first, void* second, void* third) {
    if (parser == nullptr) {
        return -8;
    }
    return ::nfs::CodeAt<int(void*, void*, void*, void*, int, int)>(0x008477d0u)(
        At<void*>(parser, 0x8), first, second, third, 1, 1);
}

// 0x00837200. Answer the buffer 0x85 into the object at [self].
//
// Preserve the native loads before borrowing the resulting buffer.
void* Buffer_837200(void* self) {
    (void)At<void* volatile>(self, 0x0);
    (void)At<void* volatile>(At<void* volatile>(self, 0x10), 0x8);
    return static_cast<unsigned char*>(At<void* volatile>(self, 0x0)) + 0x85;
}

// 0x008372F0. Write the name at [self]+0x35 into the caller's buffer.
//
// When the record at +0x10 has a formatter at +0xC0 the name goes through it
// with a field width of 0x2A; otherwise it is copied straight, bounded at 0x64.
// The plain path dereferences [self] whether or not self is null -- the
// original does the same, its `je` landing after the test and not before the
// load.
void Describe_8372f0(void* self, char* buffer) {
    if (self != nullptr && At<void*>(self, 0x10) != nullptr &&
        At<void*>(At<void*>(self, 0x10), 0xc0) != nullptr) {
        ::nfs::net::Utf8ByteMapping::Fold(
            buffer, 0x64, static_cast<char*>(At<void*>(self, 0x0)) + 0x35, 0x2a,
            At<const ::nfs::net::Utf8ByteRange*>(At<void*>(self, 0x10), 0xc0));
        return;
    }
    ::nfs::str::bytes::CopyPadded(
        buffer, static_cast<char*>(At<void*>(self, 0x0)) + 0x35, 0x64);
}

// 0x00837340. Copy the string 0xAE into the object at [self] out to the
// caller's buffer, bounded by the size the caller gives.
int Name_837340(void* self, char* buffer, int size) {
    return nfs::str::bytes::CopyTerminated(
        buffer, size, static_cast<char*>(At<void*>(self, 0x0)) + 0xae);
}

// 0x00837690. The record 0x100 into the entry the key names, or null if either
// the collection or the entry is missing.
void* Lookup_837690(void* self, void* key) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return nullptr;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return nullptr;
    }
    return At<void*>(entry, 0x100);
}

// 0x008376D0. The same record reached by position rather than by key. The
// collection accessor runs twice, once to test and once to index, as it does in
// the original.
void* At_8376d0(void* self, int index) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return nullptr;
    }
    void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
    if (entry == nullptr) {
        return nullptr;
    }
    return At<void*>(entry, 0x100);
}

// 0x00837840 and 0x00837890. Put a constant word at +0x06 of the record the key
// names. Zero comes back when it was done, -8 at every step that could not
// find the way there.
template <unsigned short Value>
int SetWord_837840(void* self, void* key) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return -8;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return -8;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return -8;
    }
    At<unsigned short>(record, 0x6) = Value;
    return 0;
}

// 0x008378E0. Hand the two trailing arguments and the object at +0x08 to
// 0x008485A0, which is where the pair of names it is given are looked at. A
// bare tail jump in the original, so nothing of its own is left behind.
void Forward_8378e0(void* self, void* first, void* second) {
    ::nfs::CodeAt<void(void*, void*, void*)>(0x008485a0u)(At<void*>(self, 0x8), first,
                                                      second);
}


// 0x00837950. The 0x80-byte string field 0x3D4 into the object at +0x08.
int Copy_837950(void* self, const char* source) {
    return ::nfs::Named<int(void*, const char*)>(&::nfs::net::SetName_8485f0)(At<void*>(self, 0x8),
                                                           source);
}






// 0x00838280. The general request with the 0x200 flag word.
int Request_838280(void* parser, void* first, void* second, void* third) {
    return RequestCompletionSession::RemoveNamedRecord(
        static_cast<RequestCompletionSession*>(parser), static_cast<const char*>(first), 0x200u, second, third);
}

// 0x00838590. The same request with 0x100000 and no trailing pair. A parser
// whose word at +0x0C already stands at five is refused with -110.
int Request_838590(void* parser, void* first) {
    if (At<int>(parser, 0xc) == 5) {
        return -110;
    }
    return RequestCompletionSession::RemoveNamedRecord(
        static_cast<RequestCompletionSession*>(parser), static_cast<const char*>(first), 0x100000u, nullptr, nullptr);
}

// 0x00837470. The BODY field of a parsed answer taken into the caller's
// buffer, either through the session's own renderer at +0xC0 or, when there is
// none, copied straight across. A field that is not there reads "Not Present".
void ReadBody_837470(void* self, void* parsed, char* destination,
                     unsigned capacity) {
    char body[0x1f4];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(At<const char*>(parsed, 0x14),
                                        Literal(NFS_AT(bodyFieldToken))),
        body, 0x1f4, Literal(NFS_AT(notPresentText)));

    void* const renderer = At<void*>(self, 0xc0);
    if (renderer != nullptr) {
        ::nfs::net::Utf8ByteMapping::Fold(
            destination, __builtin_bit_cast(int, capacity), body, 0x2au,
            static_cast<const ::nfs::net::Utf8ByteRange*>(renderer));
        return;
    }
    ::nfs::str::bytes::CopyPadded(destination, body, capacity);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008367d0, nfs::net::Create_8367d0);
NFS_DIAGNOSTIC_CODE(0x008367d0, nfs::net::Create_8367d0);
NFS_BIND_CODE(0x00836800, nfs::net::NotEmpty_836800);
NFS_DIAGNOSTIC_CODE(0x00836800, nfs::net::NotEmpty_836800);
NFS_BIND_CODE(0x008368c0, nfs::net::Size_8368c0);
NFS_DIAGNOSTIC_CODE(0x008368c0, nfs::net::Size_8368c0);
NFS_BIND_CODE(0x00836ef0, nfs::net::Apply_836ef0);
NFS_DIAGNOSTIC_CODE(0x00836ef0, nfs::net::Apply_836ef0);
NFS_BIND_CODE(0x00836fa0, nfs::net::Submit_836fa0);
NFS_DIAGNOSTIC_CODE(0x00836fa0, nfs::net::Submit_836fa0);
NFS_BIND_CODE(0x00837200, nfs::net::Buffer_837200);
NFS_DIAGNOSTIC_CODE(0x00837200, nfs::net::Buffer_837200);
NFS_BIND_CODE(0x008372f0, nfs::net::Describe_8372f0);
NFS_DIAGNOSTIC_CODE(0x008372f0, nfs::net::Describe_8372f0);
NFS_BIND_CODE(0x00837340, nfs::net::Name_837340);
NFS_DIAGNOSTIC_CODE(0x00837340, nfs::net::Name_837340);
NFS_BIND_CODE(0x00837690, nfs::net::Lookup_837690);
NFS_DIAGNOSTIC_CODE(0x00837690, nfs::net::Lookup_837690);
NFS_BIND_CODE(0x008376d0, nfs::net::At_8376d0);
NFS_DIAGNOSTIC_CODE(0x008376d0, nfs::net::At_8376d0);
NFS_BIND_CODE(0x00837840, nfs::net::SetWord_837840<1u>);
NFS_DIAGNOSTIC_CODE(0x00837840, nfs::net::SetWord_837840<1u>);
NFS_BIND_CODE(0x00837890, nfs::net::SetWord_837840<0u>);
NFS_DIAGNOSTIC_CODE(0x00837890, nfs::net::SetWord_837840<0u>);
NFS_BIND_CODE(0x008378e0, nfs::net::Forward_8378e0);
NFS_DIAGNOSTIC_CODE(0x008378e0, nfs::net::Forward_8378e0);
NFS_BIND_CODE(0x00837950, nfs::net::Copy_837950);
NFS_DIAGNOSTIC_CODE(0x00837950, nfs::net::Copy_837950);
NFS_BIND_CODE(0x00838280, nfs::net::Request_838280);
NFS_DIAGNOSTIC_CODE(0x00838280, nfs::net::Request_838280);
NFS_BIND_CODE(0x00838590, nfs::net::Request_838590);
NFS_DIAGNOSTIC_CODE(0x00838590, nfs::net::Request_838590);
NFS_BIND_CODE(0x00837470, nfs::net::ReadBody_837470);
NFS_DIAGNOSTIC_CODE(0x00837470, nfs::net::ReadBody_837470);
