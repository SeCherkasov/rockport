#include "game/audio/banks/aems_manager.h"
#include "game/audio/banks/effect_bank_catalog.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash



// 0x004CF010, 1271 bytes, cdecl, bare `ret` -- nothing is pushed by its one
// caller, 0x004D1630, and the body reads no slot of its incoming frame; the
// only stack it touches is the 0x38 bytes of its own `sub esp,0x38` at
// 0x004CF01B and what it pushes itself. `data/symbols.txt` names it
// LoadCommonIngameFiles, out of EAXSound.cpp.
//
// It is a queue-filling function and nothing else: fifteen file requests are
// handed to the loader at 0x004CEFB0, then twelve more in a loop of its own.
// There is no branch in the whole body apart from the absent-attribute
// fallbacks and the loop's own counter.
//
// The shape of the first fifteen is one block repeated. The owner is read
// fresh each time -- `mov ecx,ds:0x911FA8; mov ecx,[ecx+0x94]`, as at
// 0x004CF060 -- the attribute is looked up by key and index, an absent one
// falls back to the sixteen zero bytes of 0x006269B0, and the sixteen bytes
// that come back are pushed as the first four words of a six-word cdecl call
// to 0x004CEFB0 (`sub esp,0x10; mov ecx,esp` and four `mov`s, as at
// 0x004CF042). The two words above them are pushed before the room is made --
// `push 0x4; push N` -- so the fifth argument is N and the sixth is 4, and
// `add esp,0x18` at the far side of the call, e.g. 0x004CF06C, is the six
// words coming off again.
//
// Those sixteen bytes are a file identity: the two halves of the 64-bit hash
// of a name, the 32-bit hash of the same name, and the name itself. The
// eighth request proves it -- it skips the attribute and builds the four
// words from the literal "SIREN_MB.abk" at 0x0089793C by calling the two
// hashes directly (0x004CF23F and 0x004CF24E) -- and so does the constructor
// 0x004B8A90 the loader uses, which fills the same four fields from the empty
// string at 0x00890978.
//
// The loop at 0x004CF488 walks the twelve `const char*` at 0x008EFCC0 ..
// 0x008EFCEC -- the .fx table, "City_Dense.fx" through "Alley.fx" -- and does
// by hand what 0x004CEFB0 does for the fifteen above: it builds the 0x28-byte
// request in its own frame and calls 0x004CE960 with it. Two fields of that
// record are written by nobody, here or in the loader: +0x04 and +0x1C. The
// loader leaves them where 0x004B8A90 left them, which is untouched, so they
// are left untouched here too.
//
// The two hashes of the empty string inside the loop are that same
// constructor, inlined and then gutted: MSVC folded 0x004B8A90 in, dropped
// every store it made because the lines below overwrite all of them, and kept
// the two calls because it cannot know they have no effect. They are at
// 0x004CF4A3 and 0x004CF4AD, their answers reach nothing, and they are made
// here for the same reason -- what the original calls, we call.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00454810 Attrib_GetValuePtr -- thiscall, two stack words, `ret 0x8`.
// Ours, as nfs::attrib::GetValuePtr, hence CodeAt.
using GetValueFn = void* NFS_THISCALL(void* owner, unsigned key, unsigned index);

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl over one word, bare `ret`,
// `add esp,0x4` at the call site. Ours, as nfs::attrib::DefaultValuePtr.
using DefaultValueFn = void*(unsigned width);

// 0x004522F0 Hash64String -- cdecl over one word, the answer in edx:eax.
// Ours, as nfs::hash::Hash64String.
using Hash64Fn = unsigned long long(const char* text);

// 0x004519D0 HashString -- cdecl over one word. Ours, as nfs::HashString.
using HashFn = unsigned(const char* text);

// 0x004CEFB0 -- cdecl over six words, bare `ret`, `add esp,0x18` at every one
// of the fifteen call sites. It builds the 0x28-byte request in its own frame
// out of these six and hands it to 0x004CE960. Not ours.

// 0x004CE960 -- thiscall over two words, `ret 0x8` at 0x004CE9D2. The object
// is the loader at 0x00912270, and it is a literal at every call site, this
// body's included (`mov ecx,0x912270` at 0x004CF4C6). Not ours.

// The request 0x004CEFB0 builds and 0x004CE960 reads, 0x28 bytes. Only the
// fields the original writes are named; the two gaps are the two words
// nothing on this path ever stores into.
struct FileRequest {
    int         kind;       // +0x00
    unsigned    unset_04;   // +0x04
    unsigned    hashLow;    // +0x08
    unsigned    hashHigh;   // +0x0c
    unsigned    hash;       // +0x10
    const char* name;       // +0x14
    int         group;      // +0x18
    unsigned    unset_1c;   // +0x1c
    unsigned    zero_20;    // +0x20
    unsigned    zero_24;    // +0x24
};

constexpr auto kAttribRoot = NFS_DATA_LOCATION(bss_00911FA8);
constexpr unsigned kOwnerOffset = 0x94u;
constexpr auto kLoader = NFS_DATA_LOCATION(bss_00912270);

constexpr auto kEmptyNameAddress = NFS_DATA_LOCATION(sharedZeroSentinel);
constexpr auto kSirenNameAddress = NFS_DATA_LOCATION(rdata_0089793C);

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

void* Owner() {
    return At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kAttribRoot)), kOwnerOffset);
}

// The block that fifteen of the sixteen requests are: look the attribute up,
// fall back to the zeroes, and push what came back as four words.
void EnqueueAttribute(unsigned key, unsigned index, int group) {
    void* value = ::nfs::CodeAt<GetValueFn>(0x00454810u)(Owner(), key, index);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(0x10u);
    }

    // Read out in the original's order -- 0x004CF03C, 0x004CF049, 0x004CF04F,
    // 0x004CF055 -- and pushed as four words, not as a typed record: the
    // fourth is a `const char*` where it lands and a word where it travels.
    const unsigned hashLow = At<unsigned>(value, 0x0u);
    const unsigned hashHigh = At<unsigned>(value, 0x4u);
    const unsigned hash = At<unsigned>(value, 0x8u);
    const unsigned name = At<unsigned>(value, 0xcu);

    // The sixth word is 4 at all fifteen sites; the fifth is what varies.
    ::nfs::audio::AemsManager::QueueLoad(hashLow, hashHigh, hash, name, group, 4);
}

}  // namespace

void LoadCommonIngameFiles_4cf010() {
    EnqueueAttribute(0x9849f8dfu, 1u, 4);   // 0x004CF022
    EnqueueAttribute(0x7e6ba5c8u, 0u, 5);   // 0x004CF06F
    EnqueueAttribute(0xe48df448u, 5u, 5);   // 0x004CF0BC
    EnqueueAttribute(0xe48df448u, 4u, 5);   // 0x004CF109
    EnqueueAttribute(0xe48df448u, 3u, 5);   // 0x004CF156
    EnqueueAttribute(0xe48df448u, 1u, 5);   // 0x004CF1A3
    EnqueueAttribute(0x0663aaf3u, 0u, 5);   // 0x004CF1F0

    // 0x004CF231: the one request with no attribute behind it. The literal is
    // hashed on the spot, twice, and the two answers plus the pointer are the
    // same three words the fifteen others carry out of the database.
    {
        const unsigned long long wide =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(Text(NFS_LOCATION_ADDRESS(kSirenNameAddress)));
        const unsigned hash = ::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kSirenNameAddress)));
        ::nfs::audio::AemsManager::QueueLoad(static_cast<unsigned>(wide), static_cast<unsigned>(wide >> 32), hash, reinterpret_cast<unsigned>(Text(NFS_LOCATION_ADDRESS(kSirenNameAddress))), 5, 4);
    }

    EnqueueAttribute(0xeb1fd1bfu, 0u, 5);   // 0x004CF274
    EnqueueAttribute(0xeb1fd1bfu, 2u, 5);   // 0x004CF2C1
    EnqueueAttribute(0xeb1fd1bfu, 1u, 5);   // 0x004CF30E
    EnqueueAttribute(0xe48df448u, 2u, 5);   // 0x004CF35B
    EnqueueAttribute(0x916aa05du, 0u, 5);   // 0x004CF3A8
    EnqueueAttribute(0xe48df448u, 6u, 1);   // 0x004CF3F5
    EnqueueAttribute(0xe48df448u, 7u, 1);   // 0x004CF442

    for (const char* name : EffectBankNames()) {
        const unsigned long long wide =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(name);
        const unsigned hash = ::nfs::Named<HashFn>(&::nfs::HashString)(name);

        // 0x004CF4A3 and 0x004CF4AD: the gutted constructor. Nothing reads
        // either answer.
        (void)::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(Text(NFS_LOCATION_ADDRESS(kEmptyNameAddress)));
        (void)::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kEmptyNameAddress)));

        FileRequest request;
        request.kind = 5;                             // 0x004CF4E7
        request.hashLow = static_cast<unsigned>(wide);       // 0x004CF4D7
        request.hashHigh = static_cast<unsigned>(wide >> 32);// 0x004CF4DB
        request.hash = hash;                          // 0x004CF4C1
        request.name = name;                          // 0x004CF4D3
        request.group = 0xc;                          // 0x004CF4DF
        request.zero_20 = 0u;                         // 0x004CF4CB
        request.zero_24 = 0u;                         // 0x004CF4CF

        static_cast<::nfs::audio::AemsManager*>(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kLoader)))->QueueFileLoad(
            reinterpret_cast<const ::nfs::audio::AemsLoadRequest*>(&request), -1);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004cf010, nfs::audio::LoadCommonIngameFiles_4cf010);
NFS_DIAGNOSTIC_CODE(0x004cf010, nfs::audio::LoadCommonIngameFiles_4cf010);
