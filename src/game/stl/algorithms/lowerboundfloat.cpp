#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/legacy/file.h"
#include "game/memory/pools/objpool.h"

namespace nfs::sweep23 {

// --------------------------------------------------------------- search ----

// 0x0063FF80. lower_bound over floats, the same walk as UnsignedWordLowerBound
// over words: the count is halved, not the range.
//
// The comparison is `fcomp; fnstsw; test ah,5; jp`, which takes the "advance"
// road only when the probe is strictly below the wanted value.
float* LowerBoundFloat_63ff80(float* first, float* last, const float* value) {
    int count = static_cast<int>(last - first);
    while (count > 0) {
        const int half = count / 2;
        if (first[half] < *value) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return first;
}

// ------------------------------------------------------------------ heap ----

// 0x0066F7F0. push_heap over twenty-four-byte elements, with the value carried
// by value on the stack and the comparison behind a function pointer that
// comes last. The hole walks toward the top while the parent compares true,
// and the value lands in the hole at the end.
struct Heap24 {
    unsigned words[6];
};

using HeapLess = unsigned char (*)(const void*, const void*);

void PushHeap_66f7f0(unsigned char* base, int hole, int top, Heap24 value,
                     HeapLess less) {
    int parent = (hole - 1) / 2;
    if (top < hole) {
        do {
            unsigned char* const at = base + parent * 24;
            if (less(at, &value) == 0) {
                break;
            }
            unsigned* const out = reinterpret_cast<unsigned*>(base + hole * 24);
            const unsigned* const in = reinterpret_cast<const unsigned*>(at);
            out[0] = in[0];
            out[1] = in[1];
            out[2] = in[2];
            out[3] = in[3];
            out[4] = in[4];
            out[5] = in[5];
            hole = parent;
            parent = (hole - 1) / 2;
        } while (top < hole);
    }
    unsigned* const out = reinterpret_cast<unsigned*>(base + hole * 24);
    out[0] = value.words[0];
    out[1] = value.words[1];
    out[2] = value.words[2];
    out[3] = value.words[3];
    out[4] = value.words[4];
    out[5] = value.words[5];
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x0063ff80, nfs::sweep23::LowerBoundFloat_63ff80);
NFS_DIAGNOSTIC_CODE(0x0063ff80, nfs::sweep23::LowerBoundFloat_63ff80);
NFS_BIND_CODE(0x0066f7f0, nfs::sweep23::PushHeap_66f7f0);
NFS_DIAGNOSTIC_CODE(0x0066f7f0, nfs::sweep23::PushHeap_66f7f0);
