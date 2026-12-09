#include "core/hook.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/widgets/feobject.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool CurrentChildHasKey_524a10(const char* screen, const void* key, const void* childKey);
long long NFS_THISCALL ScaledAttribute_581760(void* self);
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first, unsigned second);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void SetField24_515b90(void* object, unsigned value);
void* SelectByName(const char* name, const void* key);
void* SelectNodeOfKind1_5251a0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x007A34F0, 871 bytes, thiscall, bare `ret` at all three exits (0x007A37EB,
// 0x007A3812, 0x007A3856) -- `this` arrives in ecx (0x007A34F7, `mov esi,ecx`)
// and nothing is on the stack. The two callers, 0x007AD490 and 0x007AD730,
// push nothing. Nothing is answered.
//
// The `push ecx` at 0x007A34F0 is not an argument either: it is the one word
// of scratch the body needs, addressed as [esp+0xC] once the four register
// saves are on top of it, and it is given back with `pop ecx` at every exit.
// The `push ebp` at 0x007A3683 is a register save, not an argument -- the
// `add esp,0xC` at 0x007A369C accounts for the three words above it and the
// matching `pop ebp` stands at 0x007A37E6. There is no SEH frame here.
//
// The head refuses twice on the flag word at profile+0x12C: bit 0 must be set
// (0x007A34F9) and bit 15 must be clear (0x007A350F). Both refusals leave
// through the same bare `ret`, and both are part of the body.
//
// Everything below reads one record through this+0x04 -- a count at its +0x2,
// a signed limit at its +0x3 and a kind at its +0x4 -- and drives the screen
// named by this+0x14 with it. The `IMPOUND_STATE_%d` strings the tail formats
// (0x008B72B8) name what the record is; `POS%d` (0x0089C32C) names the three
// widgets the middle chooses between.
//
// Two places are worth reading twice. The value at 0x007A35A7 comes back
// signed and is converted unsigned -- `fild` of the word and 2^32 from
// 0x00891214 added back when it came out negative -- and is then narrowed by
// `fstp DWORD PTR [esp+0xC]` at 0x007A35C4, so the slot is spelled `volatile
// float` rather than left to the compiler. And the truncation at 0x007A35F2
// is MSVC's _ftol at 0x007C4B80: ours, and naked, so it is spelled as a cast,
// exactly as nfs::frontend::ScaledAttribute_581760 spells the same call.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00503400: ask about the identifier at this+0x10. cdecl, three words, bare
// `ret` -- the `add esp,0xC` at 0x007A3534 covers all three. Not ours.
using AskIdFn = int(unsigned identifier, unsigned second, unsigned third);

// 0x00524920: make the child of one key current on the named screen. cdecl,
// four words. Replaced by nfs::frontend::SelectChildByKey_524920, hence
// CodeAt.
using SelectChildFn = void(const char* screen, const void* key,
                           const void* childKey, char alsoClear);

// 0x00524A10: whether that child is already the current one. cdecl, three
// words. Replaced by nfs::frontend::CurrentChildHasKey_524a10, hence CodeAt.
using CurrentChildFn = bool(const char* screen, const void* key,
                            const void* childKey);

// 0x005251A0: the entry of kind 1 behind one key. cdecl, two words. Replaced
// by nfs::frontend::SelectNodeOfKind1_5251a0, hence CodeAt.
using SelectNodeFn = void*(const char* screen, const void* key);

// 0x00515B90: put a word into that entry's +0x24. cdecl, two words. Replaced
// by nfs::frontend::SetField24_515b90, hence CodeAt. The original hoists the
// second argument over the 0x005251A0 call above it (0x007A356E, 0x007A358C),
// which is why one `add esp,0x8` stands between the two calls and another
// after them.
using SetFieldFn = void(void* object, unsigned value);

// 0x00525220: post a value under one key to the named screen. cdecl, three
// words, bare `ret`. Not ours.
using PostFn = void(const char* screen, unsigned key, unsigned value);

// 0x00524850: the node behind a name and a key. cdecl, two words. Replaced by
// nfs::frontend::SelectByName, hence CodeAt.
using SelectByNameFn = void*(const char* screen, const void* key);

// 0x00573140: format into 256 bytes of its own stack and hash the result.
// cdecl, variadic. Replaced by nfs::str::HashFormatted, hence CodeAt.
using HashFormattedFn = unsigned(const char* format, ...);

// 0x00576F10: how many records of the table at 0x0091D928 carry both keys.
// thiscall, `ret 0x8`. Replaced by nfs::frontend::CountMatches_576f10, hence
// CodeAt.
using CountMatchesFn = unsigned NFS_THISCALL(void* table, unsigned first,
                                             unsigned second);

// 0x00581760: the attribute at this+0x08 scaled and truncated. thiscall, bare
// `ret`, and its answer is the pair edx:eax. Replaced by
// nfs::frontend::ScaledAttribute_581760, hence CodeAt. Only eax is used here
// (0x007A35AC).
using ScaledFn = long long NFS_THISCALL(void* source);

constexpr auto kProfile = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRecordTable = [] { return ::nfs::frontend::CareerMarkerRecordAddress(); };
constexpr auto kPositionText = NFS_DATA_LOCATION(rdata_0089C32C);   // "POS%d"
constexpr auto kStateText = NFS_DATA_LOCATION(rdata_008B72B8);      // "IMPOUND_STATE_%d"

void PostState(void* self, unsigned value) {
    ::nfs::CodeAt<PostFn>(0x00525220u)(At<const char*>(self, 0x14),
                                           0xb94139f4u, value);
}

}  // namespace

void NFS_THISCALL RefreshImpoundState_7a34f0(void* self) {
    void* const profile = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));

    // 0x007A34F9 and 0x007A350F: two refusals on the same flag word, both of
    // them part of the body.
    if ((At<unsigned char>(profile, 0x12c) & 0x1u) == 0u) {
        return;
    }
    if (((At<unsigned>(profile, 0x12c) >> 15) & 0x1u) != 0u) {
        return;
    }

    void* const record = At<void*>(self, 0x4);
    const unsigned char kind = At<unsigned char>(record, 0x4);

    if (kind != 0u) {
        // 0x007A3527: the identifier is asked about first, and the two
        // selections plus the two field writes happen only when it answers.
        if (::nfs::CodeAt<AskIdFn>(0x00503400u)(At<unsigned>(self, 0x10),
                                                    0u, 0u) != 0) {
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
                At<const char*>(self, 0x14),
                reinterpret_cast<const void*>(0x0bc7b91fu),
                reinterpret_cast<const void*>(0x6ebbfb68u), 1);
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
                At<const char*>(self, 0x14),
                reinterpret_cast<const void*>(0x64f3a49cu),
                reinterpret_cast<const void*>(0x5079c8f8u), 1);

            ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetField24_515b90)(
                ::nfs::Named<SelectNodeFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
                    At<const char*>(self, 0x14),
                    reinterpret_cast<const void*>(0xce18427du)),
                At<unsigned>(self, 0x10));
            ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetField24_515b90)(
                ::nfs::Named<SelectNodeFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
                    At<const char*>(self, 0x14),
                    reinterpret_cast<const void*>(0x5b8f2a45u)),
                At<unsigned>(self, 0x10));
        }

        // 0x007A35A7: the scaled attribute, read unsigned and narrowed into
        // the scratch slot by the `fstp DWORD` at 0x007A35C4.
        const int raw = static_cast<int>(
            ::nfs::Named<ScaledFn>(&::nfs::frontend::ScaledAttribute_581760)(At<void*>(self, 0x8)));
        volatile float slot = static_cast<float>(static_cast<unsigned>(raw));
        const float scaled = slot;

        const int held = At<int>(
            At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kProfile)), 0x10), 0xb4);

        // 0x007A35D5: the table is a fixed global, not a field.
        const bool anyMatch =
            static_cast<int>(::nfs::Named<CountMatchesFn>(&::nfs::frontend::CountMatches_576f10)(
                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRecordTable)), 0x15u, 0u)) > 0;

        // 0x007A35DF re-reads the record, and 0x007A35EC compares its kind
        // again -- against 4 this time.
        bool posted = false;
        if (At<unsigned char>(At<void*>(self, 0x4), 0x4) == 4u) {
            if (held >= static_cast<int>(static_cast<long long>(scaled))) {
                PostState(self, 0x281dee8au);
                posted = true;
            }
        }
        if (!posted) {
            PostState(self, anyMatch ? 0xf9c73cc2u : 0x2b65a216u);
        }
    } else {
        // 0x007A3647: no kind at all.
        PostState(self, 0x2b65a216u);
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            At<const char*>(self, 0x14),
            reinterpret_cast<const void*>(0x64f3a49cu),
            reinterpret_cast<const void*>(0x0016a259u), 1);
    }

    // 0x007A3672: the signed limit decides between the tail below and the two
    // short endings at 0x007A37EC.
    if (At<signed char>(At<void*>(self, 0x4), 0x3) < 0) {
        void* const again = At<void*>(self, 0x4);
        if (At<unsigned char>(again, 0x4) == 0u) {
            // 0x007A3813.
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
                At<const char*>(self, 0x14),
                reinterpret_cast<const void*>(0x0bc7b91fu),
                reinterpret_cast<const void*>(0x0016a259u), 1);
            FEObject::HideTree(
                static_cast<FEObject*>(
                    ::nfs::Named<SelectByNameFn>(&::nfs::frontend::SelectByName)(
                        At<const char*>(self, 0x14), reinterpret_cast<const void*>(0x75721326u))));
            PostState(self, 0x2b65a216u);
            return;
        }
        // 0x007A37F7 -- reached both when the kind is 4 and when it is
        // neither 4 nor 0.
        FEObject::HideTree(
            static_cast<FEObject*>(
                ::nfs::Named<SelectByNameFn>(&::nfs::frontend::SelectByName)(
                    At<const char*>(self, 0x14), reinterpret_cast<const void*>(0x75721326u))));
        return;
    }

    // 0x007A3680: the subtree behind the same name is cleared, not marked.
    FEObject::ShowTree(
        static_cast<FEObject*>(
            ::nfs::Named<SelectByNameFn>(&::nfs::frontend::SelectByName)(
                At<const char*>(self, 0x14), reinterpret_cast<const void*>(0x75721326u))));

    // 0x007A3695: the count at +0x2 chooses one of three shapes. The `sub
    // ecx,4` and the `dec ecx` under it make the two named cases 4 and 5;
    // everything else keeps what 0x007A36A2 through 0x007A36AC placed.
    const unsigned count = At<unsigned char>(At<void*>(self, 0x4), 0x2);
    unsigned position = 1u;
    unsigned firstWord = 0x0016a259u;
    unsigned secondWord = 0x0016a259u;
    if (count == 4u) {
        position = 2u;
        secondWord = 0x0016a259u;
        firstWord = 0x001ca7c0u;
    } else if (count == 5u) {
        position = 3u;
        secondWord = 0x001ca7c0u;
        firstWord = 0x001ca7c0u;
    }

    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x14),
        reinterpret_cast<const void*>(0x5bc78037u),
        reinterpret_cast<const void*>(firstWord), 1);
    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x14),
        reinterpret_cast<const void*>(0x48095518u),
        reinterpret_cast<const void*>(secondWord), 1);

    // 0x007A36F6 and 0x007A3718: the same name hashed twice, once per key.
    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x14),
        reinterpret_cast<const void*>(0xf9a5ce86u),
        reinterpret_cast<const void*>(::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(Text(NFS_LOCATION_ADDRESS(kPositionText)), position)),
        1);
    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x14),
        reinterpret_cast<const void*>(0xebf0016eu),
        reinterpret_cast<const void*>(::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(Text(NFS_LOCATION_ADDRESS(kPositionText)), position)),
        1);

    // 0x007A3734: a one-shot at this+0x0C, cleared once it has fired.
    if (At<int>(self, 0xc) == 1) {
        const int limit = At<signed char>(At<void*>(self, 0x4), 0x3);
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            At<const char*>(self, 0x14),
            reinterpret_cast<const void*>(::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(Text(NFS_LOCATION_ADDRESS(kStateText)), limit)),
            reinterpret_cast<const void*>(0x5a8e4ebeu), 1);
        At<int>(self, 0xc) = 0;
    }

    // 0x007A376F: one pass per record, each of them either already current or
    // made current now. The count is re-read at the bottom of every turn
    // (0x007A37DA), exactly as the original re-reads it.
    if (At<unsigned char>(At<void*>(self, 0x4), 0x2) < 1u) {
        return;
    }
    int index = 1;
    do {
        const int limit = At<signed char>(At<void*>(self, 0x4), 0x3);
        const char* screen = At<const char*>(self, 0x14);
        if (index > limit) {
            // 0x007A37BB: past the limit, and nothing is asked first.
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
                screen,
                reinterpret_cast<const void*>(::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(Text(NFS_LOCATION_ADDRESS(kStateText)), index)),
                reinterpret_cast<const void*>(0x0016a259u), 1);
        } else if (!::nfs::Named<CurrentChildFn>(&::nfs::frontend::CurrentChildHasKey_524a10)(
                       screen,
                       reinterpret_cast<const void*>(
                           ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
                               Text(NFS_LOCATION_ADDRESS(kStateText)), index)),
                       reinterpret_cast<const void*>(0x5a8e4ebeu))) {
            // 0x007A37AF re-reads the screen name before the second call.
            screen = At<const char*>(self, 0x14);
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
                screen,
                reinterpret_cast<const void*>(::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(Text(NFS_LOCATION_ADDRESS(kStateText)), index)),
                reinterpret_cast<const void*>(0x001ca7c0u), 1);
        }
        ++index;
    } while (index <=
             static_cast<int>(At<unsigned char>(At<void*>(self, 0x4), 0x2)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a34f0, nfs::frontend::RefreshImpoundState_7a34f0);
NFS_DIAGNOSTIC_CODE(0x007a34f0, nfs::frontend::RefreshImpoundState_7a34f0);
