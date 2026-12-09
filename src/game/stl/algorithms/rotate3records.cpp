#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Rotate3Records, zSpeech.obj.

namespace nfs::sweep03 {
// 0x00707320: the record-sized twin of HeapSiftUp, 0x2c-byte records with the
// sort key at +0x24 -- the fourth argument is the record itself, passed by
// value the way the original's caller pushed it on the stack.
struct Record44 {
    unsigned char bytes[0x2c];
};

// 0x007070d0: pairwise-conditional swap of three 0x2c-byte records by the
// same +0x24 key, comparing `*eax`'s pair against `*edx` and a third pointer
// read from deep in the caller's frame.
void Rotate3Records(Record44* a, Record44* b, Record44* c) {
    auto key = [](Record44* r) { return *reinterpret_cast<unsigned*>(r->bytes + 0x24); };
    auto swap_rec = [](Record44* x, Record44* y) {
        Record44 tmp;
        __builtin_memcpy(&tmp, x, sizeof(Record44));
        __builtin_memcpy(x, y, sizeof(Record44));
        __builtin_memcpy(y, &tmp, sizeof(Record44));
    };
    if (key(b) < key(a)) swap_rec(a, b);
    if (key(c) < key(b)) swap_rec(b, c);
    if (key(b) < key(a)) swap_rec(a, b);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x007070d0, nfs::sweep03::Rotate3Records);
NFS_DIAGNOSTIC_CODE(0x007070d0, nfs::sweep03::Rotate3Records);
