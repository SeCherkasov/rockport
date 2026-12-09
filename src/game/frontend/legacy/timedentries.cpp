#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double NFS_THISCALL Advance_517ac0(void* self);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory



// 0x0054F350, 208 bytes, thiscall over one stack word: `mov esi,ecx` at
// 0x0054F35D and `ret 0x4` at both exits. Five callers -- 0x00559880,
// 0x00559920, 0x0057DDA0, 0x0057E400 and 0x0057E4F0 -- and every one of them
// reaches it the same way, with a sub-object of its own screen in ecx and a
// message key on the stack: 0x0057DDC1 pushes esi, the key it was handed
// itself, and sets ecx to `edi+0x30`. So the word is a message key and the
// body is that object's handler.
//
// The frame is `sub esp,0x68` and one `push esi`, which puts the argument at
// [esp+0x70] and leaves 0x68 bytes of scratch below it.
//
// The head runs whatever the key is. The global at 0x0091CB10 is read once,
// at 0x0054F350, and serves twice: a null there ends the call, and otherwise
// its byte at +0x129 is flattened to one or zero by `setne` and stored at
// self+0x1D.
//
// Key 0xC98356BA is the tick. It wants both self+0x4 (the table) and
// self+0x18 non-null, then asks 0x00517AC0 how far the clock has come. That
// answer arrives on the register stack and the original immediately puts it
// down with `fstp DWORD PTR [esp+0x70]` -- into the argument slot, which by
// then it has no further use for. That store is a narrowing to four bytes and
// both readers below re-read it, so it is a `volatile float` slot here and not
// a name: with `-O3` a plain local would stay eighty bits wide on the register
// stack and the two multiplies would be computed from a number the original
// never produced.
//
// When the byte at 0x0091CB15 is set, the elapsed time is turned into a count
// -- times 4000.0 at 0x00893718, plus 0.5 at 0x008933D4, truncated through the
// CRT's _ftol -- and handed to 0x006547A0 with a second scratch slot for the
// text. Nothing reads that text afterwards: the buffer is the 0x64 bytes of
// frame above the count and the call is the last thing to touch it. It is
// transcribed because the original does it, not because anything comes of it.
//
// Then the elapsed time again, times 10.0 at 0x00890BF8 and truncated the same
// way, against the current entry's first halfword: entries are eight bytes and
// the index is self+0x0. The compare at 0x0054F3E3 is `cmp WORD PTR
// [ebx+edi*8],ax` with `ja` past the rest, so the step happens only while that
// halfword is at or below the low sixteen bits of the count -- unsigned, and
// on sixteen bits, not on the whole answer.
//
// Key 0xC3960EB9 is the teardown: the table is freed and the slot cleared.
// Every other key does nothing beyond the head.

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

// 4000.0f, 0.5f and 10.0f, read out of the image at the point the original
// reads them rather than spelled as literals.
constexpr auto kScaleCell = NFS_DATA_LOCATION(sharedFloat4000);
constexpr auto kBiasCell = NFS_DATA_LOCATION(sharedGeneralHalf);
constexpr auto kTenthsCell = NFS_DATA_LOCATION(earlySharedFloatTen);


// 0x00517AC0: how far the clock has come. thiscall, bare `ret`, and the answer
// is left on the register stack at full width. Replaced by
// nfs::frontend::Advance_517ac0, hence CodeAt.
using AdvanceFn = long double NFS_THISCALL(void* self);

// 0x006547A0: the count printed into the caller's buffer. thiscall, `ret 0x8`.
// Replaced by nfs::frontend::FormatElapsedTime_6547a0, hence CodeAt.
using FormatFn = void* NFS_THISCALL(void* self, void* sink, unsigned flags);

// Subtitle presentation is owned by SubTitler::Settle.

// 0x004655F0: cdecl, one word. Replaced by nfs::memory::HeapFree, hence
// CodeAt.
using FreeFn = void(void* block);

constexpr unsigned kTickKey = 0xc98356bau;
constexpr unsigned kTeardownKey = 0xc3960eb9u;

// The frame the original leaves above the count: 0x0054F3BF pushes it as the
// sink and nothing reads it back.
constexpr unsigned kSinkBytes = 0x64u;

}  // namespace

void NFS_THISCALL StepTimedEntries_54f350(void* self, unsigned key) {
    void* const owner = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (owner == nullptr) {
        return;
    }
    At<unsigned char>(self, 0x1d) =
        (At<unsigned char>(owner, 0x129) != 0) ? 1u : 0u;

    if (key == kTickKey) {
        if (At<void*>(self, 0x4) == nullptr) {
            return;
        }
        if (At<void*>(self, 0x18) == nullptr) {
            return;
        }

        volatile float slot = static_cast<float>(
            ::nfs::Named<AdvanceFn>(&::nfs::frontend::Advance_517ac0)(self));

        if (Global<unsigned char>(NFS_ADDR(::nfs::video::MoviePlayback().formatElapsedTime)) != 0) {
            int count = ::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(slot) *
                    Global<const float>(NFS_LOCATION_ADDRESS(kScaleCell)) +
                Global<const float>(NFS_LOCATION_ADDRESS(kBiasCell)));
            unsigned char sink[kSinkBytes];
            ::nfs::Named<FormatFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&count, sink, 0u);
        }

        void* const table = At<void*>(self, 0x4);
        const unsigned index = At<unsigned>(self, 0x0);
        const unsigned short reached =
            static_cast<unsigned short>(::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(slot) *
                Global<const float>(NFS_LOCATION_ADDRESS(kTenthsCell))));
        const unsigned short timestamp = At<unsigned short>(table, index * 8u);
        // 0xFFFF ends the validated table. Even when the clock's low word is
        // 0xFFFF, do not consume its absent hash or advance beyond the file.
        if (timestamp == 0xffffu || timestamp > reached) {
            return;
        }

        static_cast<SubTitler*>(self)->Settle();
        ++At<int>(self, 0x0);
        return;
    }

    if (key == kTeardownKey) {
        void* const table = At<void*>(self, 0x4);
        if (table != nullptr) {
            ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(table);
            At<void*>(self, 0x4) = nullptr;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054f350, nfs::frontend::StepTimedEntries_54f350);
NFS_DIAGNOSTIC_CODE(0x0054f350, nfs::frontend::StepTimedEntries_54f350);
