#include "game/frontend/text/fengfont.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FindKeyed_585b50(unsigned key);
}  // namespace nfs::frontend
namespace nfs::sweep22 {
float NFS_THISCALL WidestSuffix_586210(void* self, const unsigned short* text, unsigned flags);
}  // namespace nfs::sweep22

// How wide and how tall a screen element draws.
//
// 0x00515520 is the sibling of 0x00514FD0 in frontend/elementorigin.cpp: the
// same twelve kinds, read through the same shape of table, answering the
// element's extent where the other answers its anchor. The byte table at
// 0x005155C8 and the jump table at 0x005155BC were read out of the image and
// are transcribed as the switch the source had:
//
//   kind 1, 7, 9, 12   the placement's own extent, copied word for word
//   kind 2             a run of text, measured and scaled by that extent
//   everything else    both slots written as zero
//
// A null element writes neither slot -- `test esi,esi; je 0x5155a2` is a real
// refusal and not an arm of the switch: it returns having touched nothing.
// So does a kind of 2 whose font is not in the table, and there the refusal
// is partial: 0x0051556A leaves before either `fstp`, so both slots keep what
// the caller had in them.
//
// Neither measurement is rounded before it is scaled. 0x00586210 and
// 0x00591FD0 both end on `fld DWORD PTR [esp+...]`, so both answers come back
// narrow already, and the `fmul` against the placement's extent is the only
// arithmetic; the `fstp DWORD PTR [eax]` that follows is what rounds the
// product. Declaring the two helpers `float` is therefore right here, and the
// same declaration stands in elementorigin.cpp for the same reason.
//
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline long double Wide(float value) { return value; }

// 0x00585B50: cdecl, one word, its own `add esp,0x4` at the call site.
using FindKeyedFn = void*(unsigned key);
// 0x00586210: thiscall, two words, `ret 0x8`, a narrow answer in st(0).
using WidestSuffixFn = float NFS_THISCALL(void* self,
                                          const unsigned short* text,
                                          unsigned flags);
// 0x00591FD0: thiscall, five words, `ret 0x14`, a narrow answer in st(0).
// The twelve kinds through the byte table at 0x005155C8 and the three targets
// at 0x005155BC.
enum class Answer { kPlacement, kText, kNothing };

Answer AnswerFor(unsigned kind) {
    switch (kind) {
        case 1: case 7: case 9: case 12: return Answer::kPlacement;
        case 2:                          return Answer::kText;
        default:                         return Answer::kNothing;
    }
}

}  // namespace

// 0x00515520. cdecl, three words, plain `ret`.
//
// Keep the measurement as a separate physical call boundary.
__attribute__((noinline)) void ElementExtent_515520(void* element, float* across, float* down) {
    if (element == nullptr) {
        return;
    }

    void* const placement = At<void*>(element, 0x2c);

    switch (AnswerFor(At<unsigned>(element, 0x18))) {
        case Answer::kPlacement:
            *across = At<float>(placement, 0x38);
            *down = At<float>(placement, 0x3c);
            return;

        case Answer::kText: {
            void* const font = ::nfs::Named<FindKeyedFn>(&::nfs::frontend::FindKeyed_585b50)(
                At<unsigned>(element, 0x24));
            if (font == nullptr) {
                return;
            }
            const unsigned short* const text =
                At<const unsigned short*>(element, 0x64);
            *across = Wide(::nfs::Named<WidestSuffixFn>(&::nfs::sweep22::WidestSuffix_586210)(
                          font, text, 0)) *
                      Wide(At<float>(placement, 0x38));
            *down = Wide(FEngFont::MeasureBlock(
                        static_cast<FEngFont*>(font), text, static_cast<int>(At<unsigned>(element, 0x70)),
                        0, 0, 0)) *
                    Wide(At<float>(placement, 0x3c));
            return;
        }

        case Answer::kNothing:
        default:
            *across = 0.0f;
            *down = 0.0f;
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515520, nfs::frontend::ElementExtent_515520);
NFS_DIAGNOSTIC_CODE(0x00515520, nfs::frontend::ElementExtent_515520);
