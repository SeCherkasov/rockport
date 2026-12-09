#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/string/original_data/split_record_addresses.h"
#include "game/text/locale_tags.h"
#include "game/string/string.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



// One body: 0x00796680, the request that asks the account server to make a new
// account out of the form the sign-up screen filled in.
//
// It ends on `ret 0xC` -- three stack words, and it takes them off itself. ecx
// is written before it is read (`mov ecx,0x9b441c` is the third instruction),
// so nothing arrives in it: stdcall. It answers the identifier the request was
// queued under, or -1.
//
// The three words are the form record at [ebp+0x8], and the two the request
// carries through to its answer, at [ebp+0xC] and [ebp+0x10]. Only the first
// is read here for anything but passing on.
//
// The whole body runs inside the same pair every walk of the request ring
// takes: the guard object at 0x009B441C through 0x007EC1BD/0x007EC1C8 and the
// counter at 0x009B4438 through the InterlockedIncrement and
// InterlockedDecrement slots at 0x0089009C and 0x008900A0. Every one of the
// nine ways out goes through the decrement and the leave, the eight refusals
// through 0x0079699C.
//
// The frame is `push ebp; mov ebp,esp; and esp,-8; sub esp,0x324`, then ebx,
// esi and edi. Four buffers and three cached pointers fill it, and each is
// proved by every `lea` and every `[esp+N]` that reaches it landing on the
// same absolute slot (S = esp after the subtraction):
//
//   S+0x000  char gender[2]      one character, 'M' or 'F';
//   S+0x004  char spam[3]        two characters, each 'Y' or 'N';
//   S+0x008  const char*         the mail address, record+0x28;
//   S+0x00C  const char*         the second mail address, record+0x6B;
//   S+0x010  char born[0x10]     the date of birth as eight digits;
//   S+0x020  const char*         the password, record+0x14;
//   S+0x024  char text[0x300]    the field list, 0x324 in all.
//
// The three pointers are cached because the original computes each one once
// with a `lea` and spills it: the same value is read back out of the frame
// forty bytes further down. Nothing else is kept there.
//
// The validation is six length ranges and it is the whole of the head. Each
// range calls bStrLen twice -- once for the floor, once for the ceiling -- and
// both calls are kept: the original makes them and `make calls` counts them.
//
//   record+0x00   name       4..0x10 characters;
//   record+0x14   password   4..0x10;
//   record+0x28   mail       7..0x32;
//   record+0x5C   day        1..0x1F, as a word, not a string;
//   record+0x60   month      1..0xC;
//   record+0x6B   mail two   7..0x32, and only when the first byte is not
//                            zero -- an empty second address is not an error.
//
// The three characters are the same three-instruction shape each time:
// `cmp X,1; setne dl; dec dl; and dl,K; add dl,B`. It answers B+K when X is 1
// and B when it is not -- 'M'/'F' for record+0x68 with K=7 and B=0x46, and
// 'Y'/'N' for record+0x69 and record+0x6A with K=0xB and B=0x4E. Written as a
// comparison it is the same value and one branch fewer, which is what the
// original was after.
//
// Both clears of a buffer are the MSVC shape for `char buf[N] = ""` -- a zero
// byte and then the rest as words. text is a `rep stos` of 0xBF words with a
// trailing word and byte; born is unrolled, and it is written out here store
// by store for the reason region.cpp gives: as a loop GCC hands the run to
// memset, where the original makes no call at all. The words go through
// ::nfs::StoreWord because the same bytes are read back below as text.
//
// The fields go out in the original's order -- NAME, PASS, MAIL, BORN, GEND,
// SPAM, then FROM and LANG when 0x0064BAB0 and 0x0064BAA0 answer anything,
// then PMAIL when the second address is not empty, and TOS set to one last.
// FROM and LANG each call their source twice, once to test and once for the
// value, and that is kept for the same reason as the double bStrLen.
//
// The request itself is 'acct' as the bytes lie (0x61636374) on the registry
// behind 0x00794F80, with 0x00794FF0 as the handler, no owner, the two words
// the caller gave, and not at the head of the ring.
//
// The original has no /GS cookie here, so there is nothing to leave out.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. Nothing here reaches an address the tree does not stand on.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

char* Offset(void* base, unsigned offset) {
    return static_cast<char*>(base) + offset;
}

// The two import slots the game reaches the counter through.
using InterlockedFn = long NFS_STDCALL(long*);

inline void CountIn(unsigned cell) {
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(cell));
}

inline void CountOut(unsigned cell) {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(cell));
}

// 0x007EC1BD / 0x007EC1C8 -- thiscall, no stack words. Ours:
// SystemMutex::Lock and SystemMutex::Unlock.
using GuardFn = void NFS_THISCALL(void*);

// 0x00460C50 -- bStrLen, cdecl, one stack word. Ours: nfs::str::Length.

// 0x004647C0 -- bSPrintf. Ours: nfs::str::Format.
using FormatFn = int(char* destination, const char* format, ...);

// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.

// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.


// 0x00794F80 -- cdecl, no arguments. Ours: ::nfs::net::LobbyCore::Global.

// PendingRequestList::AllocateAndLink retains the 793340 request packet.

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);

constexpr auto kKeyName = NFS_DATA_LOCATION(nameFieldToken);      // "NAME"
constexpr auto kKeyPassword = NFS_DATA_LOCATION(rdata_008B6D24);  // "PASS"
constexpr auto kKeyMail = NFS_DATA_LOCATION(rdata_008B6EEC);      // "MAIL"
constexpr auto kKeyBorn = NFS_DATA_LOCATION(rdata_008B6EE4);      // "BORN"
constexpr auto kKeyGender = NFS_DATA_LOCATION(rdata_008B6EDC);    // "GEND"
constexpr auto kKeySpam = NFS_DATA_LOCATION(rdata_008B6D30);      // "SPAM"
constexpr auto kKeyFrom = NFS_DATA_LOCATION(rdata_008B6DE0);      // "FROM"
constexpr auto kKeyLanguage = NFS_DATA_LOCATION(rdata_008B6DD8);  // "LANG"
constexpr auto kKeyMailTwo = NFS_DATA_LOCATION(rdata_008B6ED4);   // "PMAIL"
constexpr auto kKeyTerms = NFS_DATA_LOCATION(rdata_008B6D24, 0x8);     // "TOS"

constexpr auto kDateFormat = NFS_DATA_LOCATION(rdata_008B6EF4);    // "%04d%02d%02d"
constexpr auto kOneChar = NFS_DATA_LOCATION(singleCharacterFormat);       // "%c"
constexpr auto kTwoChars = NFS_DATA_LOCATION(rdata_008B6D38);      // "%c%c"

constexpr unsigned kTagAccount = 0x61636374u;  // "acct"
constexpr auto kHandler = &::nfs::net::LobbyCore::CompletePendingRequest;

constexpr int kTextBytes = 0x300;

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline int Length(const char* text) {
    return static_cast<int>(::nfs::str::Length(text));
}

// Whether the text is at least `floor` and at most `ceiling` characters. The
// two calls are the original's, not a slip.
inline bool LengthWithin(const char* text, int floor, int ceiling) {
    if (Length(text) < floor) {
        return false;
    }
    return Length(text) <= ceiling;
}

// `cmp X,1; setne; dec; and K; add B` -- B+K when X is one, B when it is not.
inline char PickChar(unsigned char value, int span, int base) {
    return static_cast<char>(value == 1 ? base + span : base);
}

inline void Leave() {
    CountOut(NFS_LOCATION_ADDRESS(kCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

}  // namespace

// 0x00796680. stdcall, three stack words, `ret 0xC`, answers the request's
// identifier or -1.
int NFS_THISCALL RequestAccountCreate_796680(void* /*self*/, void* record, void* first,
                                            void* second) {
    char gender[2];
    char spam[3];
    char born[0x10];
    char text[kTextBytes];

    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    CountIn(NFS_LOCATION_ADDRESS(kCounter));

    const char* const name = static_cast<const char*>(record);
    const char* const password = Offset(record, 0x14);
    const char* const mail = Offset(record, 0x28);
    const char* const mailTwo = Offset(record, 0x6b);

    if (!LengthWithin(name, 4, 0x10) || !LengthWithin(password, 4, 0x10) ||
        !LengthWithin(mail, 7, 0x32)) {
        Leave();
        return -1;
    }

    const int day = At<int>(record, 0x5c);
    if (day < 1 || day > 0x1f) {
        Leave();
        return -1;
    }
    const int month = At<int>(record, 0x60);
    if (month < 1 || month > 0xc) {
        Leave();
        return -1;
    }
    if (*mailTwo != '\0' && !LengthWithin(mailTwo, 7, 0x32)) {
        Leave();
        return -1;
    }

    born[0] = '\0';
    ::nfs::StoreWord(born, 0x1u, 0u);
    ::nfs::StoreWord(born, 0x5u, 0u);
    ::nfs::StoreWord(born, 0x9u, 0u);
    born[0xd] = '\0';
    born[0xe] = '\0';
    born[0xf] = '\0';
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(born, Literal(NFS_LOCATION_ADDRESS(kDateFormat)),
                                         At<int>(record, 0x64), month, day);

    gender[0] = '\0';
    gender[1] = '\0';
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(
        gender, Literal(NFS_LOCATION_ADDRESS(kOneChar)),
        static_cast<int>(PickChar(At<unsigned char>(record, 0x68), 7, 0x46)));

    spam[0] = '\0';
    spam[1] = '\0';
    spam[2] = '\0';
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(
        spam, Literal(NFS_LOCATION_ADDRESS(kTwoChars)),
        static_cast<int>(PickChar(At<unsigned char>(record, 0x69), 0xb, 0x4e)),
        static_cast<int>(PickChar(At<unsigned char>(record, 0x6a), 0xb, 0x4e)));

    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, 0xbfu);
    text[0x2fd] = '\0';
    text[0x2fe] = '\0';
    text[0x2ff] = '\0';

    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyName)), name);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyPassword)), password);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyMail)), mail);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyBorn)), born);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyGender)), gender);
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeySpam)), spam);

    if (::nfs::text::LocaleTags::RegionOverrideOrDefault() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyFrom)),
            ::nfs::text::LocaleTags::RegionOverrideOrDefault());
    }
    if (::nfs::text::LocaleTags::Language() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyLanguage)),
            ::nfs::text::LocaleTags::Language());
    }
    if (*mailTwo != '\0') {
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Literal(NFS_LOCATION_ADDRESS(kKeyMailTwo)), mailTwo);
    }
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kKeyTerms)), 1);

    void* const registry = ::nfs::net::LobbyCore::Global();
    const int request = ::nfs::net::PendingRequestList::AllocateAndLink(
        registry, kTagAccount, text,
        reinterpret_cast<unsigned>(kHandler), nullptr, reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);

    Leave();
    return request;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00796680, nfs::net::RequestAccountCreate_796680);
NFS_DIAGNOSTIC_CODE(0x00796680, nfs::net::RequestAccountCreate_796680);
