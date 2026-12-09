#include "game/frontend/language/language_catalog.h"
#include "core/hook.h"
#include "game/frontend/text/font_style_presets.h"
#include "core/original.h"
#include "core/field.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* Filter_7e8930(void* value);;
using Filter_7e8930Fn = void*(void* value);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// 0x00585BA0 -- fill a style record out of the three names a request carries.
//
// thiscall, one stack argument, `ret 0x4`, and the object itself comes back in
// eax on both exits.  The argument is a block whose three names are 0x100
// bytes apart: +0x8, +0x108 and +0x208.  The first two are kept as pointers at
// +0x1C and +0x20; the third is only ever handed to 0x007E8930.
//
// The argument slot is a local.  `mov [esp+0x1c],ebp` at 0x00585BD9 -- with
// six words pushed -- writes the hash of the first name into `[esp+0x4]` of
// the incoming frame, and `mov ebp,[esp+0x14]` at 0x00585C68 reads it back.
// MSVC needed ebp for the inner counter and this is where it parked the hash;
// the table at the end is keyed by that ORIGINAL hash, not by the hash of the
// name after the loop below has cut it.
//
// The loop strips a language suffix.  The table at 0x008F40F8 is ten entries
// of 0x14 bytes whose first word is a language id and whose second is its name
// -- 'ENGLISH', 'FRENCH', ... 'DANISH' -- and the inner counter runs to
// sixteen, so the six ids the table does not carry fall through to the literal
// 'UNKNOWN' at 0x008A06D4 and are compared all the same.  A cut happens only
// when the whole tail of the name from the current position equals the token
// (it is `bStrICmp`, not a prefix test), the position is past the start, and
// the character before it is an underscore; the underscore is what gets the
// zero.  The outer bound is `bStrLen` read fresh on every turn, at 0x00585C5C,
// which is the only reason the loop ends promptly after a cut.
//
// Both `cmp eax,ebx` tests -- at 0x00585C47 and 0x00585CE0 -- compare a table
// address against zero and can never hold; they are the shape MSVC gives a
// null check on the answer of an index calculation.  They are left out here,
// because writing them would say the table can be at address zero.
//
// 0x007E8930 is an indirect through +0x18 of whatever 0x009BAF64 points at,
// and it answers null when either is null; the original reads `[eax+0x24]` off
// the answer without looking, at 0x00585C99, and so does this.  That null
// comes out of a call rather than out of a branch, so it is written plainly.
//
// The four-entry table at 0x008F48B8 is {hash, word, word} and its two words
// are float bit patterns.  They are moved as words by the original and they
// are moved as words here: the default pair is 0 and 0x3F800000, which is
// 1.0f.  The zeroing of +0x24 at the head is a word too, and the value that
// lands there later is a float, so the zero goes through `StoreWord` -- two
// accesses of different kinds at one address is exactly what `make types`
// asks about.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005AF1C0 -- ours (string/string.cpp), cdecl, one stack argument.
using HashFn = unsigned(const char* text);

// 0x00460C50 bStrLen and 0x00460DD0 bStrICmp -- cdecl, bare `ret`.
using LengthFn = int(const char* text);
using CompareNoCaseFn = int(const char* left, const char* right);

// 0x007E8930 -- cdecl, one stack argument, and it guards both halves of its
// own indirection.
using LookupFn = void*(const char* name);

// 0x00503400 -- cdecl, three stack arguments, bare `ret`.
using SurfaceFn = void*(unsigned key, unsigned first, unsigned second);

constexpr int kIdLimit = 0x10;

constexpr unsigned kStylePresetCount = 4;
constinit FontStylePreset stylePresets[kStylePresetCount] = {
    {0xdca5485au, 0x41900000u, 0x40000000u},
    {0x833a8678u, 0x41b00000u, 0x40000000u},
    {0xf88a75f9u, 0x41900000u, 0x3f800000u},
    {0x71c777d7u, 0x41b80000u, 0x3f800000u},
};

FontStylePreset* StylePresets() {
    return stylePresets;
}

constexpr unsigned kDefaultScale = 0x3f800000u;  // 1.0f

}  // namespace

FontStylePreset* FindFontStylePreset(unsigned key) {
    auto* const presets = StylePresets();
    for (unsigned index = 0; index < kStylePresetCount; ++index) {
        if (static_cast<volatile FontStylePreset&>(presets[index]).key == key)
            return &presets[index];
    }
    return nullptr;
}

void* NFS_THISCALL InitNamedStyle_585ba0(void* self, void* request) {
    char* const name = static_cast<char*>(request) + 8;
    char* const second = name + 0x100;

    ::nfs::StoreWord(self, 0x08, 0u);
    ::nfs::StoreWord(self, 0x0c, 0u);
    ::nfs::StoreWord(self, 0x10, 0u);
    ::nfs::StoreWord(self, 0x14, 0u);
    ::nfs::StoreWord(self, 0x18, 0u);
    ::nfs::StoreWord(self, 0x24, 0u);
    ::nfs::StoreWord(self, 0x1c, name);
    ::nfs::StoreWord(self, 0x20, second);

    const unsigned original = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name);

    if (::nfs::CodeAt<LengthFn>(0x00460c50u)(At<char*>(self, 0x1c)) > 0) {
        int index = 0;
        do {
            for (int id = 0; id < kIdLimit; ++id) {
                const char* const token =
                    language::LanguageCatalog::NameForKey(static_cast<unsigned>(id));
                if (::nfs::Named<CompareNoCaseFn>(&::nfs::str::CompareNoCase)(
                        At<char*>(self, 0x1c) + index, token) != 0) {
                    continue;
                }
                if (index <= 0) {
                    continue;
                }
                if (At<char*>(self, 0x1c)[index - 1] != 0x5f) {
                    continue;
                }
                At<char*>(self, 0x1c)[index - 1] = 0;
                break;
            }
            ++index;
        } while (index <
                 ::nfs::CodeAt<LengthFn>(0x00460c50u)(At<char*>(self, 0x1c)));
    }

    ::nfs::StoreWord(
        self, 0x0c,
        ::nfs::Named<::nfs::frontend::Filter_7e8930Fn>(&::nfs::frontend::Filter_7e8930)(At<char*>(self, 0x20) + 0x100));
    ::nfs::StoreWord(self, 0x14,
                     ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(At<char*>(self, 0x1c)));

    const unsigned secondHash =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(At<char*>(self, 0x20));
    ::nfs::StoreWord(self, 0x18, secondHash);

    At<float>(self, 0x24) =
        static_cast<float>(At<int>(At<void*>(self, 0xc), 0x24));

    ::nfs::StoreWord(self, 0x08,
                     ::nfs::CodeAt<SurfaceFn>(0x00503400u)(secondHash, 0u, 0u));

    if (const volatile auto* const preset = FindFontStylePreset(original)) {
        ::nfs::StoreWord(self, 0x28, preset->firstBits);
        ::nfs::StoreWord(self, 0x2c, preset->secondBits);
        return self;
    }

    ::nfs::StoreWord(self, 0x28, 0u);
    ::nfs::StoreWord(self, 0x2c, kDefaultScale);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00585ba0, nfs::frontend::InitNamedStyle_585ba0);
NFS_DIAGNOSTIC_CODE(0x00585ba0, nfs::frontend::InitNamedStyle_585ba0);
