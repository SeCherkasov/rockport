#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep22 {
}  // namespace nfs::sweep22



// Measuring how much of a text fits one line of the scroll box; the caller
// AppendText (0x00522F00) is in frontend/appendtext.cpp, and this belongs
// next to it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// One `fst` of the original into four bytes.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x00586050 FEngFont::GetCharacterWidth: thiscall, `ret 0xC`; the answer
// on the x87 stack. The two characters are read as words all the way down
// (0x00569BF0, 0x007E88F0, 0x007E89D0), so the upper halves the original
// leaves in them are never looked at.
using Width513650Fn = long double NFS_THISCALL(void* font, unsigned short ch,
                                               unsigned short previous,
                                               unsigned flags);

// 0x00513650, 130 bytes. How many characters of `text` go on one line.
// Each character, sign-extended from its byte, has its width (the font at
// +0x68, the one before it, the flags at +0x70) added to a running float;
// the sum stays wide for the comparison and is stored rounded (`fst`). A
// space remembers its index. When the sum is not below the limit (the
// integer at +0x6C; NaN goes on) the answer is the last space's index if
// that is positive, else the current index; the end of the text answers
// the count. Thiscall, `ret 0x4`.
int NFS_THISCALL MeasureLine_513650(void* self, const char* text) {
    short ch = static_cast<signed char>(*text);
    ++text;
    unsigned short previous = 0;
    int index = 0;
    int space = 0;
    float width = 0.0f;
    if (ch == 0) {
        return index;
    }
    do {
        if (ch == 0x20) {
            space = index;
        }
        const long double sum =
            ::nfs::CodeAt<Width513650Fn>(0x00586050u)(
                At<void*>(self, 0x68), static_cast<unsigned short>(ch),
                previous, At<unsigned>(self, 0x70)) +
            width;
        width = Narrow(sum);
        if (sum >= static_cast<long double>(At<int>(self, 0x6c))) {
            return space > 0 ? space : index;
        }
        previous = static_cast<unsigned short>(ch);
        ch = static_cast<signed char>(*text);
        ++index;
        ++text;
    } while (ch != 0);
    return index;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513650, nfs::frontend::MeasureLine_513650);
NFS_DIAGNOSTIC_CODE(0x00513650, nfs::frontend::MeasureLine_513650);
