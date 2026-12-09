#include "game/world/roads/current_track.h"
#include "game/script/speedscript.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// LoadPrecullerBooBooScript, zTrack.obj.

// 0x00728A30 -- LoadPrecullerBooBooScript, the reader behind
// nfs::world::LoadScript_728BF0.
//
// It opens a script file, walks every line that starts with the token
// "BOOBOO:", keeps the ones whose next token is the name of the region object
// at 0x009A3A20, and for each of those sets or clears one bit of the
// hundred-and-twenty-eight by hundred-and-twenty-eight cell bitmap at
// 0x009A2F40 -- the same bitmap and the same packed index that
// nfs::world::SetGridBit_728940 and its two neighbours work on, except that
// this one owns the table outright rather than being handed an object. When
// the second argument is non-zero the whole 0x800-byte table is cleared first.
//
// The line reads `BOOBOO: <name> <word> <SET|CLR> <word> <x> <y> <z>`: the
// original throws two tokens away by calling the token reader for its side
// effect at 0x00728AC4 and 0x00728B07, and reads the last three through
// 0x00464C20, which is three token reads and three conversions of its own. Only
// x and y take part in the index; z is read and not used.
//
// What is deliberately not reproduced is the C++ exception frame: the
// `push -1; push 0x008804FB; mov eax,fs:0; ... mov fs:0,esp`, the 16-byte stack
// realignment MSVC puts under it, and the two writes into the try-level slot
// (0 at 0x00728A81, back to -1 at 0x00728BBD). This module is built with
// -fno-exceptions; the frame's only job is to run the script object's
// destructor on a throw this build cannot produce, and it has no source form.
// The destructor itself is on the ordinary path at 0x00728BC8 and is
// reproduced. Everything else is reproduced instruction for instruction.
//
// The original leaves nothing in eax on purpose -- the last thing it calls is
// the destructor, whose own answer is whatever its last `free` returned -- so
// the body is `void`. Callers that take a word back take that leftover, which
// is what the game already does.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007C4B80 is the CRT's _ftol: the argument arrives on the register stack and
// the answer comes back in edx:eax, which no C++ signature can say, so the call
// is written out. The original loads a four-byte float, so `flds` is what is
// written here. The argument is taken by reference so that the `flds` reads
// the cell the original reads and no copy goes through the coprocessor on the
// way in.
inline int TruncateThroughCrt(const float& value) {
    int low;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    __asm__ volatile("flds %1\n\t"
                     "call *%2"
                     : "=a"(low)
                     : "m"(value), "r"(target)
                     : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}

// The packed cell, as 0x00728B2D..0x00728B41 computes it: x truncated toward
// zero, divided by 32 and kept to seven bits, with y the same in the high seven
// of the fourteen. The same arithmetic the three grid bodies in
// world/scenery.cpp carry, and it is written out again rather than shared
// because the original writes it out again too -- twice, once per branch.
inline int GridIndex(const float* point) {
    const int right = TruncateThroughCrt(point[0]);
    const int low = (right >> 5) & 0x7f;
    const int deep = TruncateThroughCrt(point[1]);
    return (((deep >> 5) & 0x7f) << 7) + low;
}

// The bitmap the whole body writes into: 0x800 bytes, 0x4000 bits, one per cell
// of a 128 by 128 grid.
inline unsigned char* Bitmap() {
    return reinterpret_cast<unsigned char*>(NFS_AT(bss_009A2F40));
}

// The script reader MSVC builds on the stack. Its highest field is the word at
// +0x264 that 0x00465AF0 writes, and the frame the original reserves for it
// runs from [esp+0x28] up to the exception record -- 0x26C bytes. That is what
// is reserved here; a round number instead of the original's own reservation is
// how a foreign object gets written past the end of its buffer.
struct ScriptReader {
    unsigned char bytes[0x26c];
};

}  // namespace

// 0x00728A30, 434 bytes. cdecl -- bare `ret` at 0x00728BE1, and the two
// arguments are read off the frame pointer at [ebp+0x8] and [ebp+0xC]. The
// second is read one byte wide (`mov al,BYTE PTR [ebp+0xC]`), so only its low
// byte decides whether the table is cleared.
void LoadPrecullerBooBooScript_728a30(const char* path, int reset) {
    using CompareFn = int(const char*, const char*);

    if (static_cast<unsigned char>(reset) != 0) {
        ::nfs::ZeroWordsBlock(Bitmap(), 0x200u);
    }

    ScriptReader reader;
    ::nfs::script::SpeedScript::Construct(&reader, path, 1);

    while (::nfs::script::SpeedScript::FindNextCommand(
               &reader, reinterpret_cast<const char*>(NFS_AT(rdata_008B2AAC))) != nullptr) {
        const char* const named = ::nfs::script::SpeedScript::ReadArgument(&reader);
        const char* const wanted =
            ::nfs::world::CurrentTrackRecord()->Name();
        if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(named, wanted) != 0) {
            continue;
        }

        // 0x00728AC4: one token read purely to step over it.
        ::nfs::script::SpeedScript::ReadArgument(&reader);

        const char* const verb = ::nfs::script::SpeedScript::ReadArgument(&reader);
        // Both comparisons are made, in this order, whatever the first answers:
        // the original has no branch between them.
        const bool setting =
            ::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(
                verb, reinterpret_cast<const char*>(NFS_AT(rdata_008B2AA0, 0x8))) == 0;
        const bool clearing =
            ::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(
                verb, reinterpret_cast<const char*>(NFS_AT(rdata_008B2AA0, 0x4))) == 0;

        // 0x00728B07: a second token read for its side effect only.
        ::nfs::script::SpeedScript::ReadArgument(&reader);

        float point[3];
        ::nfs::script::SpeedScript::ReadVector3Argument(&reader, point);

        if (setting) {
            const int index = GridIndex(point);
            const unsigned char bit =
                static_cast<unsigned char>(1u << (index & 7));
            unsigned char& cell = Bitmap()[index >> 3];
            cell = static_cast<unsigned char>(cell | bit);
        } else if (clearing) {
            const int index = GridIndex(point);
            const unsigned char bit =
                static_cast<unsigned char>(1u << (index & 7));
            unsigned char& cell = Bitmap()[index >> 3];
            // The mask is written the way the original computes it -- 0xFF
            // minus the bit, not its complement -- because that is what the
            // instruction stream at 0x00728B9C carries.
            cell = static_cast<unsigned char>(
                cell & static_cast<unsigned char>(0xff - bit));
        }
    }

    ::nfs::script::SpeedScript::ReleaseBuffers(&reader);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00728a30, nfs::world::LoadPrecullerBooBooScript_728a30);
NFS_DIAGNOSTIC_CODE(0x00728a30, nfs::world::LoadPrecullerBooBooScript_728a30);
