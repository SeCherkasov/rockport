#include "game/net/sessions/document_pending_entries.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

#include <cstddef>

namespace nfs::net {
int IsClear_838160(const void* owner);;
using IsClear_838160Fn = int(const void* owner);;
unsigned Bit9_8371a0(const void* holder);;
using Bit9_8371a0Fn = unsigned(const void* holder);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Describe_8372f0(void* self, char* buffer);
void* NFS_THISCALL FindByName_7903d0(void* self, const char* name);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep11 {
}  // namespace nfs::sweep11



// Everything one record has to say about itself, gathered into 0x27C bytes.
//
// 0x00513BC0 is handed a buffer and a record and fills the buffer with the
// answers to two dozen separate questions about that record, plus its name,
// plus two blocks of text it formats. It answers with the buffer it was
// handed, which is how it is called: cdecl, two words, bare `ret`, and the
// callers -- 0x0053EDE0 among them, `ret 0x280` -- take the filled block by
// value.
//
// Three things about it are worth writing down before the code.
//
// The buffer is zeroed first, all 0x9F words of it, and most of it stays that
// way: the fields written are 0x00..0x20, 0x28..0x58, the name at 0x5C, one
// hundred bytes at 0x7C and two hundred and fifty-six at 0x17C. The word at
// 0x24 is never written at all, and the stretch from 0xE0 to 0x17C is never
// written either. A record built for a null subject is the zeroed buffer and
// nothing else -- `test esi,esi; je 0x513D9A` at the top jumps straight past
// everything to the copy out.
//
// The questions are asked with the stack cleaned once at the end of each run
// -- `add esp,0x3C` at 0x00513C67 and 0x00513D12, fifteen words each time --
// which is MSVC deferring the cleanup of fifteen cdecl calls, not a sign that
// any of them takes more arguments than it looks like. Every one of them was
// read at its own address.
//
// The word at 0x14 is the four flags 0x00837220, 0x008371C0, 0x008371E0 and
// 0x00838160 or-ed together, and all four are asked: `or edi,eax` follows each
// call, there is no short circuit. The pair at 0x1C and 0x20 is asked a second
// time on its own, and then both are wiped when 0x18 is set and either of them
// is -- 0x00513C70 through 0x00513C8E.
//
// The subject itself is kept at 0x58, and the name at 0x5C is what the ring at
// 0x0079A9E0 is then searched for: a node whose string at +0xC matches sets
// 0x04 to one and 0x00 to that node's word at +0x8. The length of the ring is
// asked again at the bottom of every turn, which is why it is not held in a
// variable here.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The local summary ends at +0x27C. The static owner at 0x0091C39C
// overlays its +0x5C suffix and has three further opaque bytes; it must
// not enlarge this local record or the 0x9F-word copy.
struct RecordSummary {
    unsigned char unk_00[92];
    char name_prefix[16];
    unsigned char unk_6C[16];
    char text_7C[100];
    unsigned char unk_E0[156];
    char text_17C[256];
};
static_assert(sizeof(RecordSummary) == 0x27c);
static_assert(offsetof(RecordSummary, name_prefix) == 0x5c);
static_assert(offsetof(RecordSummary, text_7C) == 0x7c);
static_assert(offsetof(RecordSummary, text_17C) == 0x17c);

// One record in, one number out; cdecl, bare `ret`. All of these live in the
// 0x0083xxxx band and the original reaches each of them with a plain `call`.
// 0x008371A0, 0x008373A0, 0x00837580, 0x00837B70 answers with the body's type; the other seats keep theirs.
using Ask8371a0Fn = unsigned (void* record);
using AskFn = int(void* record);

// 0x00837220: the same, with a mask of the halfword at +0xA.

// 0x00460C70 and 0x00460D20: bStrCpy and bStrCmp. Both ours.
using StringCopyFn = char*(char* destination, const char* source);
using StringCompareFn = int(const char* left, const char* right);

// 0x008372F0: format up to 0x64 bytes about the record into the buffer given.
// 0x00837340: the same for 0x100 bytes, and it takes the room as a third word.
using FillShortFn = void(void* record, char* out);
using FillLongFn = int (void* record, char* out, unsigned room);

// 0x0079A9E0: the singleton at 0x009B9418, built on first use. cdecl, nothing
// on the stack. Replaced by nfs::sweep04::GetSingleton_79a9e0.
using SingletonFn = void*();

// 0x0045D3A0: how many links stand in the ring before the one given, or how
// many there are when that one is null. thiscall, `ret 0x4`. Replaced by
// nfs::stl::RingPositionOf. The ring head is the singleton's +0x10.
using RingCountFn = int NFS_THISCALL(void* head, const void* upto);

// 0x00790370: the link standing at one index of that ring, or null. thiscall
// on the singleton itself, `ret 0x4`.
using NodeAtFn = void* NFS_THISCALL(void* self, unsigned index);

// 0x007903D0: the link of the singleton's other ring carrying one name, or
// null. thiscall, `ret 0x4`.
using FindByNameFn = void* NFS_THISCALL(void* self, const char* name);


// The original clears this run with `rep stos` and calls nothing. Written as
// the one instruction because at -O3 GCC turns a fill -- and __builtin_memset
// with it -- into a call to memset, and the original makes no call there; the
// same idiom stands in attrib/container.cpp.
inline void ZeroBytes(void* destination, unsigned size) {
    __asm__ volatile("rep stosb"
                     : "+D"(destination), "+c"(size)
                     : "a"(0u)
                     : "memory", "cc");
}

// The original moves this run with `rep movs` and calls nothing. Written as
// the one instruction because at -O3 GCC turns a copy -- and __builtin_memcpy
// with it -- into a call to memcpy, and the original makes no call there; the
// same idiom stands in attrib/container.cpp.
inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}
}  // namespace

// 0x00513BC0.
void* BuildRecordSummary_513bc0(void* destination, void* record) {
    RecordSummary summary_record;
    auto* const summary = reinterpret_cast<unsigned char*>(&summary_record);
    ZeroBytes(summary, sizeof summary_record);

    if (record != nullptr) {
        const auto* const document = static_cast<const ::nfs::net::DocumentPendingEntries*>(record);
        ::nfs::StoreWord(summary, 0x58, record);

        ::nfs::CodeAt<StringCopyFn>(0x00460c70u)(
            summary_record.name_prefix,
            ::nfs::net::DocumentPendingEntries::Name(document));

        ::nfs::StoreWord(summary, 0x50,
                         ::nfs::net::DocumentPendingEntries::TakeNotificationFlags(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x0c,
                         ::nfs::net::DocumentPendingEntries::ReadHeaderState(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x10,
                         ::nfs::net::DocumentPendingEntries::IsShownInStateOne(static_cast<::nfs::net::DocumentPendingEntries*>(record)));

        // All four are asked; the or-chain is not a short circuit.
        const int masked =
            ::nfs::net::DocumentPendingEntries::HasRequestMask(static_cast<::nfs::net::DocumentPendingEntries*>(record), 0x40u);
        const int bit12 = ::nfs::net::DocumentPendingEntries::HasRosterFlag18(document);
        const int bit13 = ::nfs::CodeAt<AskFn>(0x008371e0u)(record);
        const int clear = ::nfs::Named<::nfs::net::IsClear_838160Fn>(&::nfs::net::IsClear_838160)(record);
        ::nfs::StoreWord(summary, 0x14, masked | bit12 | bit13 | clear);

        ::nfs::StoreWord(summary, 0x30,
                         ::nfs::Named<::nfs::net::Bit9_8371a0Fn>(&::nfs::net::Bit9_8371a0)(record));

        const int gate = ::nfs::net::DocumentPendingEntries::HasHeaderBitTwo(static_cast<::nfs::net::DocumentPendingEntries*>(record));
        int first = ::nfs::net::DocumentPendingEntries::HasRosterFlag18(document);
        int second = ::nfs::CodeAt<AskFn>(0x008371e0u)(record);
        if (gate != 0 && (first != 0 || second != 0)) {
            first = 0;
            second = 0;
        }
        ::nfs::StoreWord(summary, 0x18, gate);
        ::nfs::StoreWord(summary, 0x1c, first);
        ::nfs::StoreWord(summary, 0x20, second);

        ::nfs::StoreWord(summary, 0x54,
                         ::nfs::CodeAt<AskFn>(0x00837200u)(record));
        ::nfs::StoreWord(summary, 0x28,
                         ::nfs::net::DocumentPendingEntries::IsSecondaryWordOne(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x2c,
                         ::nfs::net::DocumentPendingEntries::ReadHeaderClass(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x34,
                         ::nfs::net::DocumentPendingEntries::IsHeaderClassFive(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x38,
                         ::nfs::net::DocumentPendingEntries::IsHeaderClassOne(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x3c,
                         ::nfs::net::DocumentPendingEntries::IsShown(static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x40,
                         ::nfs::CodeAt<AskFn>(0x00837380u)(record));
        ::nfs::StoreWord(summary, 0x44,
                         ::nfs::CodeAt<AskFn>(0x00837360u)(record));

        ::nfs::Named<FillShortFn>(&::nfs::net::Describe_8372f0)(
            record, summary_record.text_7C);
        ::nfs::CodeAt<FillLongFn>(0x00837340u)(
            record, summary_record.text_17C, 0x100u);

        ::nfs::StoreWord(summary, 0x48,
                         ::nfs::net::DocumentPendingEntries::CountUnread(
                             static_cast<::nfs::net::DocumentPendingEntries*>(record)));
        ::nfs::StoreWord(summary, 0x4c,
                         ::nfs::net::DocumentPendingEntries::CountEntries(static_cast<::nfs::net::DocumentPendingEntries*>(record)));

        const char* const name = summary_record.name_prefix;

        // The ring head is embedded in the singleton at +0x10, and the
        // original hands its address over: `lea ecx,[eax+0x10]` at 0x00513D21
        // and again at 0x00513D60. Read as a field it would be one
        // dereference too many -- the word stored there is the first node,
        // not the head.
        unsigned index = 0;
        if (::nfs::CodeAt<RingCountFn>(0x0045d3a0u)(
                &At<void*>(::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), 0x10),
                nullptr) > 0) {
            for (;;) {
                void* const node = ::nfs::CodeAt<NodeAtFn>(0x00790370u)(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), index);
                if (node != nullptr &&
                    ::nfs::Named<StringCompareFn>(&::nfs::str::Compare)(
                        reinterpret_cast<const char*>(node) + 0xc, name) == 0) {
                    ::nfs::StoreWord(summary, 0x04, 1u);
                    ::nfs::StoreWord(summary, 0x00, At<unsigned>(node, 0x8));
                    break;
                }
                index += 1;
                if (static_cast<int>(index) >=
                    ::nfs::CodeAt<RingCountFn>(0x0045d3a0u)(
                        &At<void*>(::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(),
                                   0x10),
                        nullptr)) {
                    break;
                }
            }
        }

        if (::nfs::Named<FindByNameFn>(&::nfs::net::FindByName_7903d0)(
                ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), name) != nullptr) {
            ::nfs::StoreWord(summary, 0x08, 1u);
        }
    }

    // `rep movs` of 0x9F words at 0x00513DA8, and the answer is the buffer the
    // caller handed in.
    CopyForward(destination, summary, sizeof summary_record);
    return destination;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513bc0, nfs::frontend::BuildRecordSummary_513bc0);
NFS_DIAGNOSTIC_CODE(0x00513bc0, nfs::frontend::BuildRecordSummary_513bc0);
