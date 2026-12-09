#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL FindByKey_7aeb90(void* self, const void* key);
}  // namespace nfs::frontend
namespace nfs::sweep04 {
unsigned NFS_THISCALL IndexedValue_7a4d10(void* self, unsigned index);
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// Whether a customisation row matches what its lookup answers. The lookups
// it asks all read the player car database through +0x10 of the object at
// 0x0091CF90; 0x007A4D10 is ours (frontend/indexedvalue.cpp).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007A4CD0: thiscall, `ret 0x4`, setne al over a pointer (the upper
// bytes of eax are not cleared).
using Bit7a4df0Fn = unsigned char NFS_THISCALL(void* menu, unsigned index);
// 0x007A4D10: thiscall, `ret 0x4`, a word.
using Value7a4df0Fn = unsigned NFS_THISCALL(void* menu, unsigned index);
// 0x007A4B80: thiscall, `ret 0x4`, a word.
using Lookup7a4df0Fn = unsigned NFS_THISCALL(void* menu, unsigned key);

// 0x007A4DF0, 82 bytes. A null row says no. When the byte at +0x1C of the
// row is clear, the answer is whether 0x007A4B80 of +0x10 equals +0xC.
// Otherwise, when the byte at +0x28 is set, 0x007A4CD0 of +0x18 answers
// as it stands (eax passes through); else the answer is whether 0x007A4D10
// of +0x18 equals +0x14. The body never touches ecx: `this` goes on to the
// callee as it came. thiscall, one stack word, `ret 0x4`, al.
unsigned char NFS_THISCALL RowMatches_7a4df0(void* self, void* row) {
    if (row == nullptr) {
        return 0;
    }
    if (At<unsigned char>(row, 0x1c) == 0) {
        return ::nfs::CodeAt<Lookup7a4df0Fn>(0x007a4b80u)(
                   self, At<unsigned>(row, 0x10)) == At<unsigned>(row, 0xc);
    }
    if (At<unsigned char>(row, 0x28) != 0) {
        return ::nfs::CodeAt<Bit7a4df0Fn>(0x007a4cd0u)(
            self, At<unsigned>(row, 0x18));
    }
    return ::nfs::Named<Value7a4df0Fn>(&::nfs::sweep04::IndexedValue_7a4d10)(
               self, At<unsigned>(row, 0x18)) == At<unsigned>(row, 0x14);
}

// 0x007AEB90, FindByKey (ours, frontend/advance.cpp): thiscall, `ret 0x4`.
using Find7aec50Fn = void* NFS_THISCALL(void* self, const void* key);

// A row record of vtable 0x008B7518 as the finder reads it. The words at
// +0x4 and +0x8 are left as the stack had them, as the original does.
struct Row7aec50 {
    unsigned vtable;          // +0x00
    unsigned unset[2];        // +0x04
    unsigned words[3];        // +0x0C
    unsigned key;             // +0x18
    unsigned char keyed;      // +0x1C
    unsigned char pad[3];
    unsigned one;             // +0x20
    unsigned zero;            // +0x24
    unsigned char flag;       // +0x28
    unsigned char tail[3];
};

// 0x007AEC50, 69 bytes. Finds the row keyed by the stack word: a row
// record is built on the stack (vtable 0x008B7518, +0xC..+0x14 and +0x24
// cleared, +0x28 clear, the word at +0x18, +0x1C set, 1 at +0x20) and
// handed to 0x007AEB90 with `this` as it came; its answer passes through.
// thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL FindRow_7aec50(void* self, unsigned key) {
    Row7aec50 row;
    row.words[0] = 0;
    row.words[1] = 0;
    row.words[2] = 0;
    row.zero = 0;
    row.flag = 0;
    row.key = key;
    row.vtable = NFS_AT(rdata_008B7518);
    row.keyed = 1;
    row.one = 1;
    return ::nfs::Named<Find7aec50Fn>(&::nfs::frontend::FindByKey_7aeb90)(self, &row);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4df0, nfs::frontend::RowMatches_7a4df0);
NFS_DIAGNOSTIC_CODE(0x007a4df0, nfs::frontend::RowMatches_7a4df0);
NFS_BIND_CODE(0x007aec50, nfs::frontend::FindRow_7aec50);
NFS_DIAGNOSTIC_CODE(0x007aec50, nfs::frontend::FindRow_7aec50);
