#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/rooms/lobby_opponent_reply.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/reporting_roster.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
void ClearGlobals_78b740();
void ReadSessionLine_845290(void* record, const char* line);
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// One body: 0x0079BDE0, the handler that takes one message off the lobby
// connection and does with it whatever its tag says.
//
// It is never called by name -- 0x0079C410, 0x0079C910 and 0x0079C9C0 hand its
// address on -- so its shape is the shape of those registrations: cdecl, three
// stack words and a plain `ret`. Nothing is answered. The first word is never
// read at all; the second is the message and the third the object the answer
// goes to.
//
// It has no ebp frame. `sub esp,0x20` and four pushes are the whole of it, and
// ebp is taken straight afterwards as an ordinary register -- `mov ebp,[esp+
// 0x30]` at 0x0079BDE9 loads the message into it. Two locals sit in those
// 0x20 bytes, and each is proved by every `lea` and every `[esp+N]` that
// reaches it landing on the same absolute slot (E = esp on entry):
//
//   E-0x20  char name[0xC]        "OPPO0", "STAT0", "DATA0" and their kin;
//   E-0x14  int  unpacked[5]      what 0x0083B8A0 splits a DATA field into.
//
// Four tags run through it, and each is a four-character code as the bytes
// lie: 0x67616D65 is 'e','m','a','g', 0x706C6179 is 'y','a','l','p',
// 0x24727570 is 'p','u','r','$' and 0x2472666E is 'n','f','r','$'. Anything
// else is dropped.
//
// 'emag' -- the room record. The record is the answer object at +0x8, and a
// -1 there means there is no room and nothing to do. With a NAME field the
// message is merged into the record through 0x00845290, the room is taken off
// the unlisted set, and the registry is asked for its own entry under the tag
// 0x73656C66 ('f','l','e','s'). An entry with nothing at +0x130 -- and a
// registry with no session at all, which answers null -- clears the record to
// 0x19D words with -1 in the first and reconciles the roster; anything else
// falls through to the tail. Without a NAME field the record is cleared the
// same way and falls through as well. The tail reconciles the roster once more
// when 0x0078C240 answers a positive word, and then rings the notifier at +0x14
// of the singleton behind 0x0079BAC0 with a 1.
//
// Two things in that branch look like slips and are the original's. The
// registry is asked for twice over -- 0x00794F80 at 0x0079BE40 to test the
// session and again at 0x0079BE55 to fetch it -- and 0x00796D30 is called a
// second time at 0x0079BE3B with its answer thrown away. Both are kept: they
// are calls the image makes, and `make calls` counts them.
//
// The third is not a slip but a defect, and it is the original's too. The
// entry the registry answers is read at 0x0079BE66 as `mov ecx,[eax+0x130]`
// with no test in front of it, and eax is null on two of the three ways in --
// the `xor eax,eax` at 0x0079BE4C, and a lookup that found nothing. Our side
// has to reach that read the same way, so the pointer goes through an empty
// asm barrier first: without it GCC sees a load through a pointer it has just
// proved null and is free to drop the path or trap ahead of it, and the crash
// would land somewhere other than where the game's lands.
//
// 'yalp' -- the player list. It is dropped unless the singleton behind
// 0x0079BAC0 has something other than -1 at +0x1C and the answer object has a
// room. The record is merged as above, the globals at 0x009B4708 are cleared
// and refilled -- the room name from record+0x178, the word from record+0x174,
// our own name through 0x0056E340 -- and then one name per player is copied
// out of record+0x218, 0x8C apart, into the run of sixteen-byte slots at
// 0x009B475C. The count at record+0x20C is re-read every turn, which is what
// the original does; the notifier gets a 4.
//
// The original also tests `record + 0x1C` against null at 0x0079BF0A, which is
// an address inside an object it has just read through and cannot be null. It
// is not written here: the test cannot fail, and writing it would make a
// branch that GCC deletes anyway.
//
// 'pur$' and 'nfr$' -- the eight opponents. Both clear the 0x4E words at
// 0x009B9558 and then walk eight twenty-byte slots by address, from 0x009B9558
// up to 0x009B95F8, reading OPPO0..OPPO7 into each. 'pur$' also reads STAT0..7
// into the words at 0x009B95FC and TIME into 0x009B961C -- TIME once per turn,
// overwriting itself seven times, which is again the original's shape. 'nfr$'
// reads a DATA field per opponent instead, splits it with the "l*" format and
// lays the five words out across four runs, the middle one a byte set when the
// third word is exactly one. The byte at 0x009B95F8 that ends the run of names
// is 0 for 'pur$' and 1 for 'nfr$', and both finish by calling through the
// answer object's own first word with the run and the object's second word.
// That is one dereference of the object, so it is a flat table of pointers and
// not a vtable: nothing goes in ecx.
//
// Note that both of those branches take ebx and ebp -- the answer object and
// the message -- for their own use inside the loop, and re-read the two out of
// the incoming frame afterwards. Written in C++ the two names simply stay
// alive, which is the same thing.
//
// The clear of the name buffer is the MSVC shape for `char buf[0xC] = ""` and
// is written out store by store for the reason region.cpp gives: as a loop GCC
// hands the run to memset, where the original makes no call at all. The words
// go through ::nfs::StoreWord because the same bytes are read back as text.
//
// The original has no /GS cookie here, so there is nothing to leave out.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. 0x00845290 and 0x007932C0 are the two addresses nothing in
// the tree stands on.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

void CopyFixedText(char* destination, const char* source, unsigned capacity) {
    unsigned index = 0;
    for (; index + 1u < capacity; ++index) {
        const char value = source[index];
        destination[index] = value;
        if (value == '\0') {
            return;
        }
    }
    destination[index] = '\0';
}

// The load the original makes with no test in front of it. The barrier is what
// keeps GCC from noticing that this pointer is null on two of its three ways
// in; see the header.
inline void* FieldAt130(void* entry) {
    __asm__("" : "+r"(entry));
    return At<void*>(entry, 0x130);
}

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* field, int fallback);

// 0x0083B8A0 -- cdecl, four stack words. Ours:
// nfs::net::UnpackFields_83b8a0.
using UnpackFn = int(const char* text, void* buffer, int size,
                     const char* format);

// 0x004647C0 -- bSPrintf. Ours: nfs::str::Format.
using FormatFn = int(char* destination, const char* format, ...);

// 0x00845290 -- cdecl, two stack words, plain `ret`. Ours now
// (nfs::net::ReadSessionLine_845290 in src/game/net/sessions/ecsessionline.cpp), so
// the call goes through CodeAt and not OriginalAt: the same two words, the
// same cdecl. The /GS cookie of the original is not reproduced there.
using MergeFn = void(void* record, const char* text);

// 0x00796D30 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_796d30.
// 0x00794F80 -- cdecl, no arguments. Ours: ::nfs::net::LobbyCore::Global.
// 0x0079F090 -- cdecl, no arguments. Ours: nfs::net::ReportingRuntime::Global.
// 0x0079BAC0 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_79bac0.
using SingletonFn = void*();

// 0x00840C60 -- cdecl, two stack words. Ours: nfs::net::FieldForTag_840c60.
using FieldForTagFn = void*(void* self, unsigned tag);


// 0x0078C240 -- thiscall, no stack words. Ours: nfs::net::TableWord_78c240,
// which answers a pointer; the call site here compares it as a signed word.
using TableWordFn = int NFS_THISCALL(void* self);

// 0x0078B740 -- cdecl, no arguments. Ours: nfs::net::ClearGlobals_78b740. The
// call site loads 0x009B4708 into ecx and the body's first instruction writes
// ecx, so nothing arrives there and nothing is passed.
using ClearGlobalsFn = void();


// The notifier at +0x14 of the singleton behind 0x0079BAC0, reached with the
// object's own +0x1C and +0x18 behind a literal. One dereference, so nothing
// goes in ecx.
using NotifyFn = void(int what, void* run, void* context);

// The answer object's own first word, reached with its second. Same shape.
using AnswerFn = void(void* run, void* context);

constexpr auto kNameField = NFS_DATA_LOCATION(nameFieldToken);   // "NAME"
constexpr auto kTimeField = NFS_DATA_LOCATION(rdata_008B6D00);   // "TIME"
constexpr auto kOpponentFormat = NFS_DATA_LOCATION(rdata_008B7040);  // "OPPO%d"
constexpr auto kStatusFormat = NFS_DATA_LOCATION(rdata_008B7038);    // "STAT%d"
constexpr auto kDataFormat = NFS_DATA_LOCATION(rdata_008B7030);      // "DATA%d"
constexpr auto kSplitFormat = NFS_DATA_LOCATION(longListFilterFormat);     // "l*"
constexpr auto kEmptyText = NFS_DATA_LOCATION(sharedZeroSentinel);       // ""

constexpr auto kGlobalState = NFS_DATA_LOCATION(bss_0091CF90);

constexpr auto kRoomWord = NFS_DATA_LOCATION(bss_009B4748);
constexpr auto kPlayerNames = NFS_DATA_LOCATION(bss_009B475C);

alignas(8) constinit LobbyOpponentReply opponentReply{};

LobbyOpponentReply& OpponentReply() {
    return opponentReply;
}

constexpr unsigned kTagRoom = 0x67616d65u;      // 'e','m','a','g'
constexpr unsigned kTagPlayers = 0x706c6179u;   // 'y','a','l','p'
constexpr unsigned kTagStandings = 0x24727570u; // 'p','u','r','$'
constexpr unsigned kTagResults = 0x2472666eu;   // 'n','f','r','$'
constexpr unsigned kTagSelf = 0x73656c66u;      // 'f','l','e','s'

constexpr unsigned kRecordWords = 0x19du;
constexpr unsigned kOpponentWords = sizeof(LobbyOpponentReply) / sizeof(unsigned);
constexpr int kNameBytes = LobbyOpponentReply::NameBytes;

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline const char* Text(void* message) {
    return At<const char*>(message, 0x10);
}

inline const char* Field(void* message, const char* name) {
    return ::nfs::net::ParameterLookup::Find(Text(message), name);
}

// `char name[0xC] = ""` as MSVC writes it -- unrolled, never a `rep`.
inline void ClearName(char* name) {
    name[0] = '\0';
    ::nfs::StoreWord(name, 0x1u, 0u);
    ::nfs::StoreWord(name, 0x5u, 0u);
    name[0x9] = '\0';
    name[0xa] = '\0';
    name[0xb] = '\0';
}

// The record goes back to all ones and the first word to -1.
inline void ClearRecord(void* record) {
    ::nfs::ZeroWordsBlock(record, kRecordWords);
    At<int>(record, 0x0) = -1;
}

inline void Reconcile(void* record) {
    ReportingRoster::Reconcile(
        static_cast<ReportingRuntimePrefix*>(
            ::nfs::net::ReportingRuntime::Global()), record);
}

// The notifier of the singleton behind 0x0079BAC0, which both of the first two
// branches end on with a number of their own.
inline void Notify(int what) {
    void* const state = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
    NotifyFn* const notify = At<NotifyFn*>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(state))->field_14, 0u);
    if (notify == nullptr) {
        return;
    }
    notify(what, Offset(state, 0x1c), static_cast<RegistryRuntimePrefix*>(static_cast<void*>(state))->field_18);
}

}  // namespace

// 0x0079BDE0. cdecl, three stack words, plain `ret`, nothing answered. The
// first word is never read.
void HandleLobbyMessage_79bde0([[maybe_unused]] void* unused, void* message,
                               void* answer) {
    char name[0xc];
    int unpacked[5];

    const unsigned tag = At<unsigned>(message, 0x8);

    if (tag == kTagRoom) {
        if (At<int>(answer, 0x8) == -1) {
            return;
        }
        void* const record = Offset(answer, 0x8);

        if (Field(message, Literal(NFS_LOCATION_ADDRESS(kNameField))) != nullptr) {
            ::nfs::Named<MergeFn>(&::nfs::net::ReadSessionLine_845290)(record, Text(message));
            PersonaRecordCache::PruneUnlisted(
                static_cast<PersonaRecordCache::Storage*>(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)()),
                record);
            ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)();

            void* entry = nullptr;
            if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) !=
                nullptr) {
                entry = ::nfs::Named<FieldForTagFn>(&::nfs::net::FieldForTag_840c60)(
                    At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
                    kTagSelf);
            }
            if (FieldAt130(entry) == nullptr) {
                ClearRecord(record);
                Reconcile(record);
                return;
            }
        } else {
            ClearRecord(record);
        }

        if (::nfs::CodeAt<TableWordFn>(0x0078c240u)(
                ::nfs::net::ReportingRuntime::Global()) > 0) {
            Reconcile(record);
        }
        Notify(1);
        return;
    }

    if (tag == kTagPlayers) {
        void* const state = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
        if (At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(state))->field_1c, 0u) == -1) {
            return;
        }
        if (At<int>(answer, 0x8) == -1) {
            return;
        }
        void* const record = Offset(answer, 0x8);

        ::nfs::net::LobbyCore::ClearRequests(
            ::nfs::net::LobbyCore::Global());
        ::nfs::Named<MergeFn>(&::nfs::net::ReadSessionLine_845290)(record, Text(message));
        ::nfs::Named<ClearGlobalsFn>(&::nfs::net::ClearGlobals_78b740)();

        CopyFixedText(&NFS_OBJ(bss_009B4708, .value[0]),
                      static_cast<const char*>(Offset(record, 0x178)),
                      sizeof(::nfs::copy::Bss_009B4708::value));
        Global<unsigned>(NFS_LOCATION_ADDRESS(kRoomWord)) = At<unsigned>(record, 0x174);
        CopyFixedText(
            &NFS_OBJ(bss_009B474C, .value[0]),
            ::nfs::frontend::SelectedIdentityStorage(
                Offset(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalState)), 0x134)),
            sizeof(::nfs::copy::Bss_009B474C::value));

        auto* const player_names = reinterpret_cast<
            ::nfs::copy::Bss_009B475C_00*>(NFS_LOCATION_ADDRESS(kPlayerNames));
        for (int index = 0;
             index < 4 && index < At<int>(record, 0x20c);
             ++index) {
            CopyFixedText(
                player_names[index].value,
                static_cast<const char*>(Offset(
                    record, 0x218u + 0x8cu * static_cast<unsigned>(index))),
                sizeof(player_names[index].value));
        }

        Notify(4);
        return;
    }

    if (tag == kTagStandings) {
        AnswerFn* const done = At<AnswerFn*>(answer, 0x0);
        if (done == nullptr) {
            return;
        }
        auto& reply = OpponentReply();
        ::nfs::ZeroWordsBlock(&reply, kOpponentWords);

        for (unsigned index = 0; index != LobbyOpponentReply::OpponentCount; ++index) {
            ClearName(name);
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(
                name, Literal(NFS_LOCATION_ADDRESS(kOpponentFormat)), index);
            ::nfs::net::ParameterValueReader::Read(
                Field(message, name), reply.names[index],
                kNameBytes, Literal(NFS_LOCATION_ADDRESS(kEmptyText)));

            ::nfs::Named<FormatFn>(&::nfs::str::Format)(name, Literal(NFS_LOCATION_ADDRESS(kStatusFormat)),
                                                 index);
            reply.status[index] =
                ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(Field(message, name), 0);

            reply.time = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
                Field(message, Literal(NFS_LOCATION_ADDRESS(kTimeField))), 0);
        }

        reply.kind = 0u;
        done(&reply, At<void*>(answer, 0x4));
        return;
    }

    if (tag != kTagResults) {
        return;
    }
    AnswerFn* const done = At<AnswerFn*>(answer, 0x0);
    if (done == nullptr) {
        return;
    }
    auto& reply = OpponentReply();
    ::nfs::ZeroWordsBlock(&reply, kOpponentWords);

    for (unsigned index = 0; index != LobbyOpponentReply::OpponentCount; ++index) {
        ClearName(name);
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(name, Literal(NFS_LOCATION_ADDRESS(kOpponentFormat)),
                                             index);
        if (::nfs::net::ParameterValueReader::Read(
                Field(message, name), reply.names[index], kNameBytes,
                Literal(NFS_LOCATION_ADDRESS(kEmptyText))) <= 0) {
            continue;
        }

        ::nfs::Named<FormatFn>(&::nfs::str::Format)(name, Literal(NFS_LOCATION_ADDRESS(kDataFormat)), index);
        ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(Field(message, name), unpacked,
                                             kNameBytes, Literal(NFS_LOCATION_ADDRESS(kSplitFormat)));

        reply.first[index] = unpacked[0];
        reply.second[index] = unpacked[1];
        const bool equal = unpacked[2] == 1;
        reply.equal[index] = static_cast<unsigned char>(equal);
        if (!equal) {
            reply.third[index] = unpacked[3];
        }
        reply.fourth[index] = static_cast<unsigned char>(unpacked[4]);
    }

    reply.kind = 1u;
    done(&reply, At<void*>(answer, 0x4));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079bde0, nfs::net::HandleLobbyMessage_79bde0);
NFS_DIAGNOSTIC_CODE(0x0079bde0, nfs::net::HandleLobbyMessage_79bde0);
