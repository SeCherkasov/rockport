#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend



// 0x0059B110 -- what the online screen does once a request has come back.
//
// cdecl, two stack arguments, bare `ret`. The first is the request record --
// its +0xC is a four-character tag read as a word -- and the second is the
// party the answer is about; it may be null, and the original then uses the
// empty string at 0x00890978 in its place.
//
// The body has two halves that share nothing but their tail. A tag of zero is
// not a message at all: it raises the flag at +0x13C of the frontend state,
// pokes the shell, and opens the screen whose name is the word at 0x008F32B0
// with a one-bit mask built out of the mode byte at +0xC of the state --
// 0 -> 1, 1 -> 2, 2 -> 4, 3 -> 8, anything else 0. The last arm of that ladder
// is written `setne`/`dec`/`and 8` in the original, which is the same table
// with its default spelled out rather than branched to.
//
// Every other tag posts a notice. The string it carries is looked up by a hash
// chosen from the tag, and the two ways the original writes that lookup are
// kept apart here on purpose. Three of the tags reach 0x0059B1E3, where the
// fallback lookup is INLINED -- two `call 0x0056BB80` with the second key
// 0x9BB9CCC3 -- and the other three reach 0x0056BC10, which is that same pair
// written as a function. Collapsing both onto one spelling would leave
// `make calls` looking at a body that calls one helper where the original
// calls another.
//
// The tail belongs to neither half: whatever happened, the state's +0x19C is
// pushed down into +0x1A0, +0x19C becomes 2 and +0x17C is cleared.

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

// 0x0056C6E0 -- cdecl, one stack argument, bare `ret`: give the notice back.
using ReleaseFn = void(void* notice);

// 0x00516A90 -- thiscall, nothing on the stack, bare `ret`. Its answer is
// dropped here; the original calls it for what it does, not what it says.
using PokeShellFn = void* NFS_THISCALL(void* shell);

// 0x00525940 -- thiscall, `ret 0x10`: open a screen by name.
using GotoScreenFn = void NFS_THISCALL(void* shell, const char* screen,
                                       unsigned first, unsigned second,
                                       unsigned third);

// 0x00524920 -- cdecl, four stack arguments, bare `ret`.

// 0x0056BB80 HashTable_FindByHash -- the key arrives in edx and nothing in
// eax; MSVC handed it a register of its own choosing. Ours already
// (frontend/findorfallback.cpp), which is why it is reached with `CodeAt`.
using FindByHashFn = void* NFS_REGPARM3(unsigned unused_eax, unsigned key);

// 0x0056BC10 -- cdecl, one stack argument, bare `ret`: the same lookup with
// the fallback key written into it.

// 0x00598970 -- cdecl and variadic: `lea eax,[esp+0x20]` past the seventh
// word is a `va_start`, and the callers differ in how much they put after it.
// Here there is nothing after it at all.
using PostFn = void(const char* who, const void* name, unsigned a, unsigned b,
                    unsigned c, unsigned d, void* text, ...);

constexpr auto kEmptyString = NFS_DATA_LOCATION(sharedZeroSentinel);
constexpr unsigned kFallbackText = 0x9bb9ccc3u;

void PostNotice(const char* who, void* text) {
    ::nfs::CodeAt<PostFn>(0x00598970u)(
        who, reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kEmptyString)), 1u, 0x417b2601u,
        0x0b1fb0b6u, 0x0b1fb0b6u, text);
}

}  // namespace

void HandleRequestResult_59b110(void* request, void* about) {
    void* const notice = Global<void*>(NFS_AT(bss_0091D26C));
    if (notice != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(notice);
        Global<void*>(NFS_AT(bss_0091D26C)) = nullptr;
    }

    if (At<unsigned>(request, 0xc) == 0) {
        At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x13c) = 1;
        ::nfs::CodeAt<PokeShellFn>(0x00516a90u)(NFS_OBJ(publishedFrontendController));

        const int mode = At<signed char>(NFS_OBJ(bss_0091CF90, .field_00), 0xc);
        unsigned mask;
        if (mode == 0) {
            mask = 1u;
        } else if (mode == 1) {
            mask = 2u;
        } else if (mode == 2) {
            mask = 4u;
        } else {
            mask = (mode == 3) ? 8u : 0u;
        }

        ::nfs::frontend::ScreenPackageStack::SwitchAs<GotoScreenFn>(
            NFS_OBJ(publishedFrontendController), Global<const char*>(NFS_AT(data_008F32B0)), 0u,
            mask, 0u);
    } else {
        const char* const who =
            (about != nullptr) ? At<const char*>(about, 0x10)
                               : reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmptyString));

        // Package lookup hashes the name synchronously; give it a terminated
        // snapshot so malformed state cannot scan beyond this physical field.
        char package[sizeof(::nfs::copy::Bss_0091D220::text)];
        const char* const source = &NFS_OBJ(bss_0091D220, .text[0]);
        unsigned i = 0;
        for (; i + 1u < sizeof(package); ++i) {
            const char value = source[i];
            package[i] = value;
            if (value == '\0') { break; }
        }
        package[i] = '\0';
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(package), 0x47ff4e7cu, 0x6ebbfb68u, 1u);

        const unsigned tag = At<unsigned>(request, 0xc);
        unsigned inlined = 0u;
        bool useInlined = true;
        if (tag == 0x7567616du) {
            inlined = 0x331f4f58u;
        } else if (tag == 0x66756c6cu) {
            inlined = 0xd155595au;
        } else if (tag == 0x70617373u) {
            inlined = 0xb5eaa702u;
        } else {
            useInlined = false;
        }

        if (useInlined) {
            void* text = ::nfs::CodeAt<FindByHashFn>(0x0056bb80u)(0u, inlined);
            if (text == nullptr) {
                text = ::nfs::CodeAt<FindByHashFn>(0x0056bb80u)(0u,
                                                                kFallbackText);
            }
            PostNotice(who, text);
        } else {
            unsigned key;
            if (tag == 0x61737461u) {
                key = 0x1c098ddfu;
            } else if (tag == 0x696e7670u) {
                key = 0x4ad41e75u;
            } else {
                key = 0x7aa591ccu;
            }
            PostNotice(who, reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(key)));
        }
    }

    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    At<unsigned>(state, 0x1a0) = At<unsigned>(state, 0x19c);
    At<unsigned>(state, 0x19c) = 2;
    At<unsigned>(state, 0x17c) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059b110, nfs::frontend::HandleRequestResult_59b110);
NFS_DIAGNOSTIC_CODE(0x0059b110, nfs::frontend::HandleRequestResult_59b110);
