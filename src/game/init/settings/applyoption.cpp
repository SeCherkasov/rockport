#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/runtime/flow/launch_flags.h"
#include "game/frontend/online/lobby_endpoint_defaults.h"
#include "game/sim/game_speed.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/race/session/session_startup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL StoreName_56e380(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
int Format(char* destination, const char* format, ...);
int ToLong(const char* text);
}  // namespace nfs::str



// ApplyOption, EA library unit 00.

// 0x0078A900, 1225 bytes. cdecl -- bare `ret` at 0x0078ADC8 -- with two stack
// words: a name at [esp+0x50] and a value at [esp+0x5C], both read once at the
// top into ebp and ebx and never written again.
//
// One name-and-value pair set against thirty-one names in a row. There is no
// switch and no early exit: every name is compared, in this order, even after
// one of them has matched. That is not decoration -- 'FORCECLIENTSHUTDOWN'
// stands twice in the list and both arms write the same byte, and the two arms
// that write a port accept two names each -- so the order and the repetition
// are kept as they stand.
//
// The comparison is 0x00460DD0 (bStrICmp, cdecl, two words, answering zero on
// a match) and the numbers come from 0x00460F80 (bStrToLong, cdecl, one word).
// Four names take text rather than a number: two copy with 0x00460C70
// (bStrCpy), one with 0x00460CA0 (bStrNCpy), and two hand an address to
// 0x0083FB40, which turns dotted text into a word.
//
// Three of them reach into the object at 0x0091CF90, a hundred and thirty-four
// words in: 0x0056E380, 0x0056E3C0 and 0x0056E400, all thiscall with one stack
// word (`ret 0x4`).
//
// 'ONLINEDEBUGDRAW' is the one name whose value is read and thrown away: the
// original calls bStrToLong and does nothing with the answer. It is called
// here for the same reason -- the call is what the original does.
//
// 'GAMESPEED' is the one number that is not stored as one: it goes through the
// register stack, `fild` from a slot of the frame and `fmul` by the float at
// 0x00890DC4, and lands at 0x00901B1C as a float. The store is the rounding:
// the original's `fstp DWORD PTR` narrows there and nowhere else.
//
// 'CLIENTIP%d' is three names, not one: the loop builds the name for 0, 1 and
// 2 with 0x004647C0 (bSPrintf) into a local and compares each in turn. The
// table it writes into stands at 0x009B40F8 and is reached through a barrier,
// or GCC unrolls the three steps into three absolute addresses the image never
// mentions.
//
// The buffer 'NetworkPasswd' copies into is cleared by the original as a byte,
// seven words, a word and a byte -- 0x20 bytes -- and it is cleared the same
// way here. A loop or an initialiser would become a call to memset, which the
// original does not make; the same goes for the 0x40 bytes cleared at
// 0x009B4128 for 'SKIPFEPLAYERCAR', which the original clears with one
// `rep stos DWORD`.

namespace nfs::init {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The names are the game's own strings, not copies of them.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline void ZeroWords(void* place, unsigned count) {
    void* to = place;
    unsigned n = count;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(n), "+a"(value)
                         :
                         : "memory");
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

using CompareFn = int(const char* left, const char* right);
using ToLongFn = int(const char* text);
using CopyBoundedFn = char*(char* destination, const char* source, int room);
using PrintFn = int(char* destination, const char* format, ...);
using ToAddressFn = unsigned (const char* text);
using SetTextFn = void NFS_THISCALL(void* self, const char* text);

bool Named(const char* name, unsigned text) {
    return ::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(name, Text(text)) == 0;
}

int Number(const char* value) {
    return ::nfs::Named<ToLongFn>(&::nfs::str::ToLong)(value);
}

// The object three of these names write into.
void* Account() {
    return static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
}

}  // namespace

void ApplyOption_78a900(const char* name, const char* value) {
    if (Named(name, NFS_AT(rdata_008B6880))) {  // SKIPFE
        Global<int>(NFS_AT(bss_00926064)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6870))) {  // SKIPFEPLAYERCAR
        ZeroWords(reinterpret_cast<void*>(NFS_AT(bss_009B4128)), 0x10u);
        ::nfs::CodeAt<CopyBoundedFn>(0x00460ca0u)(
            &NFS_OBJ(bss_009B4128, .value[0]), value, 0x3f);
        ::nfs::race::RuntimeLaunchOptions::Current().playerCarName = &NFS_OBJ(bss_009B4128, .value[0]);
    }
    if (Named(name, NFS_AT(rdata_008B6860))) {  // SKIPFENUMAICARS
        Global<int>(NFS_AT(bss_00926080)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6850))) {  // SKIPFENUMLAPS
        ::nfs::race::RuntimeLaunchOptions::Current().lapCount = static_cast<unsigned>(Number(value));
    }
    if (Named(name, NFS_AT(rdata_008B683C))) {  // SKIPFETRACKNUMBER
        ::nfs::race::RuntimeLaunchOptions::Current().trackNumber = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6830))) {  // SKIPMOVIES
        Global<int>(NFS_AT(retailSkipMovies)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B681C))) {  // FORCECLIENTSHUTDOWN
        NFS_OBJ(forceClientShutdown, .enabled) = Number(value) != 0 ? 1 : 0;
    }
    if (Named(name, NFS_AT(rdata_008B680C))) {  // ONLINEENABLED
        Global<int>(NFS_AT(retailOnlineEnabled)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B67FC))) {  // USERECORDABLE
        Global<int>(NFS_AT(bss_00926118)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B67F0))) {  // GAMESPEED
        const int scaled = Number(value);
        sim::SetGameSpeedPercent(sim::GameSpeedOverride(), scaled,
                                 Global<const float>(NFS_AT(earlySharedFloat0p01)));
    }
    if (Named(name, NFS_AT(rdata_008B67E0))) {  // DOSCREENPRINTF
        Global<int>(NFS_AT(bss_00926140)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B67D0))) {  // ONLINEDEBUGDRAW
        (void)Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B67C4))) {  // AICONTROL
        if (Number(value) != 0) {
            Global<unsigned char>(NFS_AT(data_0090D5FA)) = 1;
        }
    }
    if (Named(name, NFS_AT(rdata_008B67B4))) {  // NEWCARSMOOTHING
        Global<unsigned char>(NFS_AT(data_00905D50)) = Number(value) != 0 ? 1 : 0;
    }
    if (Named(name, NFS_AT(rdata_008B67A8))) {  // ISSERVER
        Global<int>(NFS_AT(networkServerMode)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6798))) {  // NUMCLIENTCARS
        ::nfs::race::ClientCarCountSetting() = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B678C))) {  // SERVERIP
        ::nfs::race::ServerPeerAddressSetting() =
            ::nfs::net::IPv4SocketAddress::ParseWord(value);
    }
    if (Named(name, NFS_AT(rdata_008B6780))) {  // SERVERPORT
        Global<unsigned short>(NFS_AT(data_00905DF8)) =
            static_cast<unsigned short>(Number(value));
    }

    // CLIENTIP0, CLIENTIP1, CLIENTIP2.
    for (int index = 0; index < 3; ++index) {
        char built[0x40];
        ::nfs::Named<PrintFn>(&::nfs::str::Format)(built, Text(NFS_AT(rdata_008B6774)), index);
        if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(name, built) == 0) {
            int* const table = ::nfs::OpaqueAt<int>(NFS_AT(configuredClientAddresses));
            table[index] = ::nfs::net::IPv4SocketAddress::ParseWord(value);
        }
    }

    if (Named(name, NFS_AT(rdata_008B681C))) {  // FORCECLIENTSHUTDOWN, the second time
        NFS_OBJ(forceClientShutdown, .enabled) = Number(value) != 0 ? 1 : 0;
    }
    if (Named(name, NFS_AT(rdata_008969B0))) {  // SOUND
        const int mask = Number(value);
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) = Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) & mask;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = mask;
    }
    if (Named(name, NFS_AT(rdata_008B6764))) {  // DIAGNOSTICLEVEL
        Global<int>(NFS_AT(data_00905E00)) =
            static_cast<unsigned short>(Number(value));
    }
    if (Named(name, NFS_AT(rdata_008B6754))) {  // NetworkDebug
        Global<int>(NFS_AT(bss_009B4170)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6744))) {  // NetworkUserName
        ::nfs::Named<SetTextFn>(&::nfs::frontend::StoreName_56e380)(Account(), value);
    }
    if (Named(name, NFS_AT(rdata_008B6730))) {  // NetworkUseLobbies
        Global<int>(NFS_AT(networkUseLobbies)) = Number(value);
    }
    if (Named(name, NFS_AT(rdata_008B6720)) ||     // NetworkLobbyIP
        Named(name, NFS_AT(rdata_008B6710))) {     // LobbyServerAddr
        CopyFixedText(::nfs::frontend::DefaultLobbyHost(), value,
                      ::nfs::frontend::kDefaultLobbyHostCapacity);
    }
    if (Named(name, NFS_AT(rdata_008B66FC)) ||     // NetworkLobbyPort
        Named(name, NFS_AT(rdata_008B66EC))) {     // LobbyServerPort
        ::nfs::frontend::DefaultLobbyPort() =
            static_cast<unsigned short>(Number(value));
    }
    if (Named(name, NFS_AT(rdata_008B66DC))) {  // NetworkPasswd
        char password[0x20];
        ZeroWords(password, 8u);
        CopyFixedText(password, value, sizeof(password));
        ::nfs::CodeAt<SetTextFn>(0x0056e400u)(Account(), password);
    }
    if (Named(name, NFS_AT(rdata_008B66CC))) {  // NetworkPersona
        ::nfs::CodeAt<SetTextFn>(0x0056e3c0u)(Account(), value);
    }
    if (Named(name, NFS_AT(rdata_008B66BC))) {  // NetworkGameName
        CopyFixedText(&NFS_OBJ(bss_009B4180, .prefix), value,
                      sizeof(::nfs::copy::Bss_009B4180));
    }
    if (Named(name, NFS_AT(rdata_008B66AC))) {  // AutomaticLogin
        Global<int>(NFS_AT(bss_009B4178)) = Number(value);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0078a900, nfs::init::ApplyOption_78a900);
NFS_DIAGNOSTIC_CODE(0x0078a900, nfs::init::ApplyOption_78a900);
