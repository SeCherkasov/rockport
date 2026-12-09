#include "game/net/original_data/presence_text_records.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/containers/pair_range.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* FindChar(char* text, int ch);;
using FindCharFn = char*(char* text, int ch);;
}  // namespace nfs::str

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::stl {
unsigned* NFS_THISCALL CopyTwoWords(unsigned* self, const unsigned* source);
}  // namespace nfs::stl
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep49 {
int Insert_844710(void* table, const void* key, void* function, void* context);
}  // namespace nfs::sweep49



// One body: 0x0079C260, the callback the peer pool carries in its +0x24 slot.
//
// 0x0079C470 and 0x0079C840 put it there through 0x0083E410, and the pool calls
// it from 0x0083E220 and 0x0083E290 as `fn(pool[+0x20], pool[+0x1C], value)` --
// three cdecl words. Only the third is read here; the first two are the two
// context words the pool was configured with, and this callback ignores them.
// It answers 1 when the record was taken and 0 when it was refused, which is
// what the pool tests with `test eax,eax` before counting the value in.
//
// What it does with the record:
//
//   * the field block at record+0x90 carries "V", the protocol version. Not
//     0x2EF67 and the record is refused -- but only after the map below has
//     been brought up to date, which is why the refusal is a flag carried
//     through rather than an early return;
//   * the map on the registry (0x0079BAC0's singleton) is keyed by the
//     record's first word. The record is looked up with 0x00794E70 and, when
//     it is not there, inserted with 0x0079B680 as the pair {key, -1}. An
//     insert that did not happen -- 0x0079B680 answering false in the second
//     byte of its pair -- refuses the record;
//   * a refused record that had to be inserted also counts down the registry's
//     +0xF4.
//
// A record that is neither refused nor rejected is then registered by name.
// The name is the text at record+0x4C up to the first '^', or its first 0x3F
// bytes when there is none, and it goes into the session's table at +0x3C
// through 0x00844710 with the handler 0x0079BC10 and the record's first word
// as the context. The handle 0x00844710 answers lands in the map node's +0x10;
// a negative handle is replaced by the "P" field of the same field block, and
// a positive one is halved.
//
// The buffer for the name is 0x40 bytes and the copy up to '^' is not bounded
// by it: a record whose text has no '^' within 0x40 bytes writes past the
// buffer, and the terminator goes wherever the length says. That is the
// original's own arithmetic -- `lea ecx,[edi-0x4c]` at 0x0079C33F with no
// clamp -- and it is kept.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. 0x00794E70 and 0x0079B680 are still the game's.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// `rep stos` over whole words, written as the instruction the original uses:
// at -O3 a loop or an initialiser would become a call to memset.
void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

// 0x0079BAC0 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_79bac0.
using SingletonFn = void*();

// 0x0083A670 / 0x0083ABC0 -- the named value and its number. Ours:
// ::nfs::net::ParameterLookup::Find and nfs::str::ParseInt.
using ParseIntFn = int(const char* text, int fallback);

// 0x00794E70 -- thiscall, two stack words, `ret 0x8`. The map's find: the node
// goes both into eax and through the first argument, and the key is the first
// word of what the second argument points at. The answer for "not there" is
// the map's own end, the node at registry+0x4. Ours:
// nfs::stl::FindSigned<Node18> (stl/treeinst.cpp).
using FindNodeFn = void* NFS_THISCALL(void* registry, void** found,
                                      const void* key);

// 0x0078F860 -- thiscall, one stack word: copy the two words. Ours:
// nfs::stl::CopyTwoWords.
using CopyPairFn = unsigned* NFS_THISCALL(unsigned* pair,
                                          const unsigned* source);

// 0x0079B680 -- thiscall, two stack words, `ret 0x8`. The map's insert: the
// answer is {node, inserted} in the five bytes the first argument points at.
// Ours: nfs::stl::TreeInsertUniqueBy (stl/treeinst.cpp).
using InsertNodeFn = void* NFS_THISCALL(void* registry, void* result,
                                        const unsigned* value);

// 0x00460F20 / 0x00460CA0 -- bStrChr and bStrNCpy. Ours: nfs::str::FindChar
// and nfs::str::CopyN.
using FindCharFn = char*(const char* text, int ch);
using CopyNFn = char*(char* destination, const char* source, unsigned count);

// 0x00794F80 -- cdecl, no arguments. Ours:
// ::nfs::net::LobbyCore::Global.

// 0x00844710 -- cdecl, four stack words. Ours: nfs::sweep49::Insert_844710.
using RegisterFn = int(void* table, const void* key, void* function,
                       void* context);

constexpr auto kKeyVersion = NFS_DATA_LOCATION(presenceVersionKey);  // "V"
constexpr auto kKeyFallback = NFS_DATA_LOCATION(presencePKey);  // "P"

constexpr int kProtocolVersion = 0x2ef67;

constexpr unsigned kRecordFields = 0x90u;
constexpr unsigned kRecordName = 0x4cu;

constexpr unsigned kRegistryEnd = 0x04u;
constexpr unsigned kRegistryCount = 0xf4u;

constexpr unsigned kNodeValue = 0x10u;

constexpr unsigned kSessionTable = 0x3cu;
constexpr unsigned kHandler = 0x0079bc10u;

constexpr unsigned kNameBytes = 0x40u;

}  // namespace

// 0x0079C260. cdecl, three stack words, plain `ret`.
int AdmitPlayerRecord_79c260(void* /*poolFirst*/, void* /*poolSecond*/,
                             void* record) {
    void* const registry = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();

    char* const fields = &At<char>(record, kRecordFields);
    bool refused = false;
    if (::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(fields, Text(NFS_LOCATION_ADDRESS(kKeyVersion))),
            -1) != kProtocolVersion) {
        refused = true;
    }

    void* found = nullptr;
    ::nfs::CodeAt<FindNodeFn>(0x00794e70u)(registry, &found, record);

    void* node = found;
    if (found == At<void*>(registry, kRegistryEnd)) {
        // Not in the map: insert the pair {record's first word, -1}. The
        // original builds the pair in one temporary and copies it into a
        // second before handing it over, and both are kept -- the second is
        // what 0x0079B680 reads.
        int absent = -1;
        containers::PairWords pair;
        pair.InitializeFrom(record, &absent);

        unsigned carried[2];
        ::nfs::Named<CopyPairFn>(&::nfs::stl::CopyTwoWords)(
            carried, reinterpret_cast<const unsigned*>(&pair));

        struct Result {
            void* node;
            unsigned char inserted;
        } result;
        ::nfs::CodeAt<InsertNodeFn>(0x0079b680u)(registry, &result,
                                                 carried);
        if (result.inserted == 0) {
            return 0;
        }
        node = result.node;
        if (refused) {
            At<int>(registry, kRegistryCount) -= 1;
            return 0;
        }
    } else if (refused) {
        return 0;
    }

    char name[kNameBytes];
    ZeroWords(name, kNameBytes / 4u);

    char* const source = &At<char>(record, kRecordName);
    char* const caret = ::nfs::Named<::nfs::str::FindCharFn>(&::nfs::str::FindChar)(source, '^');
    if (caret != nullptr) {
        // The original counts from the record, not from the text, and takes
        // 0x4C back off: the same length, and the same absence of a bound.
        const unsigned taken = static_cast<unsigned>(caret - source);
        ::nfs::Named<CopyNFn>(&::nfs::str::CopyN)(name, source, taken);
        name[taken] = '\0';
    } else {
        ::nfs::Named<CopyNFn>(&::nfs::str::CopyN)(name, source, kNameBytes - 1u);
        name[kNameBytes - 1u] = '\0';
    }

    int handle = ::nfs::Named<RegisterFn>(&::nfs::sweep49::Insert_844710)(
        At<void*>(::nfs::net::LobbyCore::Global(), kSessionTable), name,
        CodeAddress<void*>(kHandler), At<void*>(record, 0x0));
    At<int>(node, kNodeValue) = handle;

    if (handle < 0) {
        handle = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(fields,
                                                    Text(NFS_LOCATION_ADDRESS(kKeyFallback))),
            -1);
        At<int>(node, kNodeValue) = handle;
    }

    if (At<int>(node, kNodeValue) > 0) {
        At<int>(node, kNodeValue) = At<int>(node, kNodeValue) / 2;
    }
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079c260, nfs::net::AdmitPlayerRecord_79c260);
NFS_DIAGNOSTIC_CODE(0x0079c260, nfs::net::AdmitPlayerRecord_79c260);
