#include "game/net/documents/web_offer_control_text.h"
#include "game/net/legacy/cweboffer.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// AdvanceRing and RewriteActionLine, EA library unit 19.

// Rewrites one script-buffer action line and drains the stream reader queue.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// One byte read through inline asm, so that GCC cannot recognise the walk
// below and emit a call to `strlen`: the original makes no call there. The
// original spells the same walk out inline at 0x00842D60.
inline unsigned ReadByte(const char* at) {
    unsigned value;
    __asm__ volatile("movzbl (%1), %0" : "=r"(value) : "r"(at) : "memory");
    return value;
}

unsigned TextLength(const char* text) {
    const char* cursor = text;
    while (ReadByte(cursor) != 0u) {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00842CF0 -- replaces the action line of a script buffer with the text of
// action `index` and re-expands the goto that follows it.
//
// cdecl, `ret` with no operand, two stack arguments, nothing answered: the
// three exits leave three different values in eax and no caller looks.
//
// Buffer layout as this body reads it:
//   +0x0000  the write cursor into the text
//   +0x0004  the room the text may take
//   +0x0210  a scratch line of 0x1000 bytes
//   +0x1210  cleared to zero on both failure exits
//   +0x1214  where the action text belongs
//   +0x1218  where the text after it begins
//   +0x121C  and +0x1220 a pending pair; when they differ the byte the second
//            one points at is stamped with '%' and both are cleared
//
// The index is bounded 1..8 by a *signed* pair of tests; zero and negative go
// to the same exit as nine and above, which truncates the text and clears
// +0x1210. That bound is the original's and is kept as written.
//
// The tail moves the text after the action out of the way with 0x007C4840 --
// the copy the original calls, not one of ours -- and only then writes the
// action text over the gap with an inline `rep movs`. Doing it in the other
// order would overwrite the source of the move.
void RewriteActionLine_842cf0(void* buffer, int index) {
    if (index <= 0 || index >= 9) {
        *static_cast<char*>(At<void*>(buffer, 0x00)) = 0;
        At<int>(buffer, 0x1210) = 0;
        return;
    }

    char* line = static_cast<char*>(buffer) + 0x210;

    ::nfs::net::ParameterTextEditor::PutInteger(
        line, __builtin_bit_cast(int, 0x1000u), reinterpret_cast<const char*>(NFS_AT(rdata_008C6B64)), index);

    char* pendingEnd = At<char*>(buffer, 0x1220);
    if (At<char*>(buffer, 0x121c) != pendingEnd) {
        *pendingEnd = '%';
        At<int>(buffer, 0x121c) = 0;
        At<int>(buffer, 0x1220) = 0;
    }

    const int span = At<int>(buffer, 0x1218) - At<int>(buffer, 0x1214);
    const unsigned length = TextLength(line);
    char* cursor = At<char*>(buffer, 0x00);

    const int measured = __builtin_bit_cast(int, reinterpret_cast<unsigned>(::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(buffer), cursor, ::nfs::net::WebOfferLast())));
    const int reach = measured + 1 - static_cast<int>(reinterpret_cast<unsigned>(cursor));

    if (reach - span + static_cast<int>(length) > At<int>(buffer, 0x04)) {
        *cursor = 0;
        At<int>(buffer, 0x1210) = 0;
        return;
    }

    char* after = At<char*>(buffer, 0x1218);
    const int moved = static_cast<int>(reinterpret_cast<unsigned>(cursor)) -
                      static_cast<int>(reinterpret_cast<unsigned>(after)) + reach;

    ::nfs::memory::Copy(At<char*>(buffer, 0x1214) + length, after,
                                       static_cast<unsigned>(moved));

    {
        void* out = At<char*>(buffer, 0x1214);
        const void* in = line;
        unsigned left = length;
        __asm__ volatile("rep movsb"
                         : "+D"(out), "+S"(in), "+c"(left)
                         :
                         : "memory");
    }

    void** targets = reinterpret_cast<void**>(NFS_AT(data_0090D334));
    __asm__("" : "+r"(targets));
    ::nfs::net::CWebOffer::ExpandRequestLine(
            static_cast<::nfs::net::CWebOffer*>(buffer), static_cast<const char*>(targets[index]), reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        ::nfs::net::WebOfferDefaultGoto());
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00842cf0, nfs::audio::RewriteActionLine_842cf0);
NFS_DIAGNOSTIC_CODE(0x00842cf0, nfs::audio::RewriteActionLine_842cf0);
