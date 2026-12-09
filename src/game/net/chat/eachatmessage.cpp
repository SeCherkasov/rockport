#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/language_services.h"
#include "game/string/string.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/stats/race_countdown_notices.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* Record_513db0(void* out, void* subject);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL AddOrNotifyPeer_79dbd0(void* self, const char* name, const char* description);
void NFS_THISCALL DropListed_793670(void* self, const char* name, int value);
void NFS_THISCALL DropPending_7936f0(void* self, const char* name, int value, unsigned flags);
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// One body: 0x0079E6E0, the handler that turns one incoming chat message into
// a line on the screen -- or, when its flags say so, into something that is
// not a line at all.
//
// It is never called by name: 0x0079F050 hands its address on, so its shape is
// the shape of that registration -- cdecl, three stack words, a plain `ret`
// and nothing answered. ecx is written before it is read, and the frame is
// reached through ebp, so nothing arrives in a register. The first word is
// only passed on, the second is the message, the third the chat sink.
//
// The frame is `push ebp; mov ebp,esp; and esp,-8; sub esp,0xB44`, then ebx,
// esi and edi. Seven places fill it, and each is proved by every `lea` and
// every `[esp+N]` that reaches it landing on the same absolute slot (S = esp
// after the subtraction):
//
//   S+0x000  char  flag            zeroed at 0x0079E767, set to one by the
//                                  two private-message branches;
//   S+0x004  char  sender[0x40]    the name out of the "N" field;
//   S+0x044  char  line[0x100]     the line that goes to the sink;
//   S+0x144  char  empty[0x100]    zeroed and never written again -- it goes
//                                  out as a "%s" argument and is always the
//                                  empty string. It is the original's, not a
//                                  slip of ours: the format strings carry a
//                                  "%s%s" pair where the second half was once
//                                  a rank or a clan tag;
//   S+0x244  char  body[0x400]     the text out of the "T" field;
//   S+0x644  unsigned record[0x9F] the record 0x00513DB0 answers, copied in
//                                  by `rep movsd` at 0x0079E9F3;
//   S+0x8C4  unsigned char temp[0x280]  the buffer that call writes through.
//
// One thing about the flag is worth naming outright, because it looks like a
// defect and is not ours. It is written as a byte at 0x0079E767 and again as a
// byte at 0x0079EA68 and 0x0079EAA7, and it is read at 0x0079EB33 as a whole
// word: `mov edx,DWORD PTR [esp+0xc]`. The three bytes above it are written by
// nothing at all, so what the original hands the sink is one meaningful byte
// and three of whatever that slot of the frame happened to hold.
//
// That is not reproducible and it is not worth reproducing: an uninitialised
// read in C++ lets the compiler answer anything at all, which is a wider set
// than the frame's. The word is zeroed here and the byte written into it, so
// what goes out is 0 or 1 -- one of the values the original can produce, and
// the only one it produces when that slot of the stack is clean. If the sink
// tests the whole word rather than its low byte, the original is the body with
// the defect and this one is not, and that difference is deliberate.
//
// Four of the five clears are the MSVC shape for `char buf[N] = ""` -- a zero
// byte and then the rest as words through `rep stos`, with a trailing word and
// byte. They go through ::nfs::ZeroWordsBlock, which is that same `rep stosl`:
// written as a loop GCC hands each run to memset, and the original makes no
// such call.
//
// What the body does, in the original's order:
//
//   the sender comes out of the "N" field. A name that starts "To " has its
//   first two characters overwritten with "->" -- the message is one we sent;
//   the flags come out of the "F" field through 0x0083AD80, and from there the
//   body is a ladder of four tests on them, each of which ends the function:
//
//     0x00020000  the text goes to the sink's peer list, 0x0079DBD0;
//     0x08000000  the text is a number and goes to 0x00793670;
//     0x74000040  the same number, and the flags with it, to 0x007936F0;
//     0x00100000  a race-control message. It is dropped unless the object at
//                 0x0091CF90 has something at +0x13C. PAUSE and TIME land on
//                 the singleton behind 0x0079BAC0 -- PAUSE as a byte at
//                 +0x10C, true when the field is anything but zero, TIME as a
//                 word at +0x108 with -1 for a missing field. HURRY sets one
//                 of the two bytes at 0x009B41C8 and 0x009B41C9: -1 the
//                 second, 1 the first, anything else neither;
//     0x00080000  the mirror of the one above -- dropped unless that same
//                 +0x13C is empty, and it sets the byte at +0x10D.
//
//   with none of those flags the message is a line. The text is read, and if
//   the object behind 0x0078C730 has something at +0xF8 the sender is looked
//   up through 0x00513DB0: a record whose word at +0x58 is set and whose word
//   at +0x30 is set as well is a sender we do not show, and the message is
//   dropped. Note that the record is copied out of the buffer the call wrote
//   through and read from the copy, which is what the `rep movsd` is for.
//
//   the line itself is composed by the tag at message+0x8, and both tags are
//   four-character codes as the bytes lie -- 0x63686174 is 'chat' and
//   0x70726976 is 'priv'. 'chat' has two forms by bit 0x08000000 of
//   message+0xC; 'priv' has two by whether the sender was rewritten to "-> ",
//   and both of its forms set the flag byte. Any other tag composes nothing
//   and leaves the line as the empty string it was cleared to.
//
//   last comes the sink. 0x0078BB00 gets first refusal on the pair; a line of
//   no length is dropped; and the sink's own two words at +0x0 and +0x4 must
//   both be set. The call is through the first of them with the second as its
//   leading argument -- one dereference, so this is a flat table of pointers
//   and not a vtable, and nothing goes in ecx. The last argument is
//   `(message->[0xC] >> 0x15) & 0xFFFFFF01`, which is the original's mask and
//   not a tidy boolean.
//
// Two words on the calls that look wrong and are not. 0x0056BC10 takes one
// argument, and the word pushed in front of it at 0x0079EA40 and 0x0079EA72 is
// not its -- it is the last argument of the bSPrintf that follows, put on the
// stack early. The `add esp,0x4` after the call is what says so. And both
// 0x0083A670 calls that look like three-argument calls are two-argument ones
// with the fourth argument of the read that follows pushed early in the same
// way.
//
// The original has no /GS cookie here, so there is nothing to leave out.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. 0x0078BB00 is the one address here nothing in the tree
// stands on.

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

// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* field, int fallback);

// 0x004647C0 -- bSPrintf. Ours: nfs::str::Format.
using FormatFn = int(char* destination, const char* format, ...);

// 0x00460C50 -- bStrLen, cdecl, one stack word. Ours: nfs::str::Length.

// 0x0056BC10 -- cdecl, ONE stack word. Ours: nfs::frontend::FindOrFallback.

// 0x0079DBD0 -- thiscall, two stack words, `ret 0x8`. Ours:
// nfs::net::AddOrNotifyPeer_79dbd0.
using AddPeerFn = void NFS_THISCALL(void* self, const char* name,
                                    const char* description);

// 0x00793670 -- thiscall, two stack words, `ret 0x8`. Ours
// (net/droprecord.cpp), hence CodeAt.
using NameAndNumberFn = void NFS_THISCALL(void* self, const char* name,
                                          int number);

// 0x007936F0 -- thiscall, three stack words, `ret 0xC`. Ours
// (net/droprecord.cpp), hence CodeAt.
using NameNumberFlagsFn = void NFS_THISCALL(void* self, const char* name,
                                            int number, unsigned flags);

// 0x0079BAC0 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_79bac0.
// 0x0078C730 -- cdecl, no arguments. Ours: nfs::frontend::SingletonAt9b4c08.
using SingletonFn = void*();

// 0x00513DB0 -- cdecl, two stack words, plain `ret`; it fills the buffer it is
// given and answers it. Ours: nfs::frontend::Record_513db0.
using RecordFn = void*(void* out, void* subject);

// 0x0078BB00 -- thiscall, two stack words, `ret 0x8`, answers a byte. Not
// replaced.
using ClaimFn = bool NFS_THISCALL(void* self, const char* name,
                                  const char* text);

// The sink's own slot at +0x0, reached with the word at +0x4 in front. One
// dereference of the sink, so this is a flat table of pointers, and nothing
// goes in ecx.
using SinkFn = void(void* context, const char* line, unsigned flag, int zero,
                    unsigned mask);

constexpr auto kNameField = NFS_DATA_LOCATION(rdata_008B6F04, 0x8);   // "N"
constexpr auto kFlagsField = NFS_DATA_LOCATION(rdata_008B7100, 0xc);  // "F"
constexpr auto kTextField = NFS_DATA_LOCATION(rdata_008B7100, 0x8);   // "T"
constexpr auto kPauseField = NFS_DATA_LOCATION(rdata_008B6E7C);  // "PAUSE"
constexpr auto kTimeField = NFS_DATA_LOCATION(rdata_008B6D00);   // "TIME"
constexpr auto kHurryField = NFS_DATA_LOCATION(rdata_008B6E74);  // "HURRY"
constexpr auto kEmptyText = NFS_DATA_LOCATION(sharedZeroSentinel);   // ""

constexpr auto kPlainFormat = NFS_DATA_LOCATION(twoWordsFormat);    // "%s %s"
constexpr auto kNamedFormat = NFS_DATA_LOCATION(rdata_008B70E8);    // "%s%s> %s"
constexpr auto kToFormat = NFS_DATA_LOCATION(rdata_008B7100);       // "%s> %s"
constexpr auto kFromFormat = NFS_DATA_LOCATION(rdata_008B70F4);     // "%s%s %s> %s"

constexpr auto kGlobalState = NFS_DATA_LOCATION(bss_0091CF90);

constexpr unsigned kPrivateName = 0xda2b33afu;

constexpr unsigned kTagChat = 0x63686174u;     // 'chat'
constexpr unsigned kTagPrivate = 0x70726976u;  // 'priv'

constexpr unsigned kFlagPeer = 0x00020000u;
constexpr unsigned kFlagNumber = 0x08000000u;
constexpr unsigned kFlagNumberAndFlags = 0x74000040u;
constexpr unsigned kFlagControl = 0x00100000u;
constexpr unsigned kFlagControlOff = 0x00080000u;

constexpr int kSenderBytes = 0x40;
constexpr int kLineBytes = 0x100;
constexpr int kBodyBytes = 0x400;
constexpr unsigned kRecordWords = 0x9fu;

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline const char* Field(void* message, unsigned name) {
    return ::nfs::net::ParameterLookup::Find(
        At<const char*>(message, 0x10), Literal(name));
}

// `char buf[N] = ""` as MSVC writes it: the zero byte, then the rest through
// `rep stosl` with the trailing word and byte the count leaves over.
inline void ClearText(char* text, unsigned bytes) {
    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, (bytes - 4u) / 4u);
    text[bytes - 3u] = '\0';
    text[bytes - 2u] = '\0';
    text[bytes - 1u] = '\0';
}

}  // namespace

// 0x0079E6E0. cdecl, three stack words, plain `ret`, nothing answered.
void HandleChatMessage_79e6e0(void*, void* message, void* sink) {
    unsigned flag;
    char sender[kSenderBytes];
    char line[kLineBytes];
    char empty[kLineBytes];
    char body[kBodyBytes];
    unsigned record[kRecordWords];
    unsigned char temp[0x280];

    ClearText(sender, kSenderBytes);
    ClearText(empty, kLineBytes);
    ClearText(line, kLineBytes);
    ClearText(body, kBodyBytes);
    flag = 0u;

    ::nfs::net::ParameterValueReader::Read(Field(message, NFS_LOCATION_ADDRESS(kNameField)), sender,
                                           kSenderBytes, Literal(NFS_LOCATION_ADDRESS(kEmptyText)));
    if (sender[0] == 'T' && sender[1] == 'o' && sender[2] == ' ') {
        sender[0] = '-';
        sender[1] = '>';
    }

    const unsigned flags =
        ::nfs::net::ParameterValueReader::ParseFlagMask(Field(message, NFS_LOCATION_ADDRESS(kFlagsField)), 0u);

    if ((flags & kFlagPeer) != 0u) {
        ::nfs::net::ParameterValueReader::Read(Field(message, NFS_LOCATION_ADDRESS(kTextField)), body,
                                               kBodyBytes,
                                               Literal(NFS_LOCATION_ADDRESS(kEmptyText)));
        ::nfs::Named<AddPeerFn>(&::nfs::net::AddOrNotifyPeer_79dbd0)(sink, sender, body);
        return;
    }

    if ((flags & kFlagNumber) != 0u) {
        const int number = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            Field(message, NFS_LOCATION_ADDRESS(kTextField)), 0);
        ::nfs::Named<NameAndNumberFn>(&::nfs::net::DropListed_793670)(sink, sender, number);
        return;
    }

    if ((flags & kFlagNumberAndFlags) != 0u) {
        const int number = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            Field(message, NFS_LOCATION_ADDRESS(kTextField)), 0);
        ::nfs::Named<NameNumberFlagsFn>(&::nfs::net::DropPending_7936f0)(sink, sender, number,
                                                      flags);
        return;
    }

    if ((flags & kFlagControl) != 0u) {
        if (At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalState)), 0x13c) == nullptr) {
            return;
        }
        ::nfs::net::ParameterValueReader::Read(Field(message, NFS_LOCATION_ADDRESS(kTextField)), body,
                                               kBodyBytes,
                                               Literal(NFS_LOCATION_ADDRESS(kEmptyText)));

        void* const control = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
        const int paused = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(body, Literal(NFS_LOCATION_ADDRESS(kPauseField))),
            0);
        static_cast<RegistryRuntimePrefix*>(static_cast<void*>(control))->field_10c =
            static_cast<unsigned char>(paused != 0);

        At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(control))->field_108, 0u) = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(body, Literal(NFS_LOCATION_ADDRESS(kTimeField))),
            -1);

        const int hurry = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(body, Literal(NFS_LOCATION_ADDRESS(kHurryField))),
            0);
        if (hurry == -1) {
            PendingRaceCountdownNotices().hurryDown = 1u;
        } else if (hurry == 1) {
            PendingRaceCountdownNotices().hurryUp = 1u;
        }
        return;
    }

    if ((flags & kFlagControlOff) != 0u) {
        if (At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalState)), 0x13c) != nullptr) {
            return;
        }
        static_cast<RegistryRuntimePrefix*>(::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)())->field_10d = 1u;
        return;
    }

    ::nfs::net::ParameterValueReader::Read(Field(message, NFS_LOCATION_ADDRESS(kTextField)), body,
                                           kBodyBytes, Literal(NFS_LOCATION_ADDRESS(kEmptyText)));

    void* const holder = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
    if (At<void*>(holder, 0xf8) != nullptr) {
        void* const filled =
            ::nfs::Named<RecordFn>(&::nfs::frontend::Record_513db0)(temp, sender);
        ::nfs::CopyWords(record, filled, kRecordWords);
        if (record[0x58u / 4u] != 0u && record[0x30u / 4u] != 0u) {
            return;
        }
    }

    const unsigned tag = At<unsigned>(message, 0x8);
    if (tag == kTagChat) {
        if ((At<unsigned>(message, 0xc) & 0x08000000u) != 0u) {
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(line, Literal(NFS_LOCATION_ADDRESS(kPlainFormat)),
                                                 sender, body);
        } else {
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(line, Literal(NFS_LOCATION_ADDRESS(kNamedFormat)),
                                                 sender, empty, body);
        }
    } else if (tag == kTagPrivate) {
        const unsigned named =
            ::nfs::frontend::FindOrFallback(kPrivateName);
        if (sender[0] == '-' && sender[1] == '>' && sender[2] == ' ') {
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(
                line, Literal(NFS_LOCATION_ADDRESS(kToFormat)), reinterpret_cast<const char*>(named),
                body);
        } else {
            ::nfs::Named<FormatFn>(&::nfs::str::Format)(
                line, Literal(NFS_LOCATION_ADDRESS(kFromFormat)), sender, empty,
                reinterpret_cast<const char*>(named), body);
        }
        flag = 1u;
    }

    if (!::nfs::CodeAt<ClaimFn>(0x0078bb00u)(sink, sender, body) &&
        static_cast<int>(::nfs::str::Length(line)) > 0) {
        SinkFn* const call = At<SinkFn*>(sink, 0x0);
        void* const context = At<void*>(sink, 0x4);
        if (call != nullptr && context != nullptr) {
            const unsigned mask = (At<unsigned>(message, 0xc) >> 0x15) &
                                  0xffffff01u;
            call(context, line, flag, 0, mask);
        }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079e6e0, nfs::net::HandleChatMessage_79e6e0);
NFS_DIAGNOSTIC_CODE(0x0079e6e0, nfs::net::HandleChatMessage_79e6e0);
