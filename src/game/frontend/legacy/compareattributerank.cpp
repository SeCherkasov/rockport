#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// CompareAttributeRank, EA library unit 04.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056ECC0 -- thiscall, one stack argument, `ret 4`. The two zero words the
// original pushes before it are not its arguments: it takes only the last one,
// and the two that stay behind become the second and third arguments of the
// 0x0051E1A0 that follows. That is what makes the frame balance.
using LookupRecordFn = void* NFS_THISCALL(void* table, void* key);
// 0x0051E1A0 -- thiscall, three stack arguments, `ret 0xC`; builds a twenty-byte
// attribute handle in `this`, with the record it resolves to at +0x08.
using OpenHandleFn = void NFS_THISCALL(void* handle, void* key, int a, int b);
// 0x0045A430 -- Attrib_HandleRelease. thiscall, no stack arguments, `ret`.

}  // namespace

// ---------------------------------------------------------------------------
// 0x007AE450 -- order two records by the byte at +0x59 of the attribute each
// one names.
//
// cdecl, two arguments, `ret`, and the answer is 0 or 1: `xor edx,edx; cmp;
// setg dl`. That is a sort predicate, not a three-way comparison.
//
// The table both lookups go through is chosen by the index at 0x009B9D5C. Only
// 0 and 1 are in range; anything else leaves the table pointer null, and the
// original then hands that null to 0x0056ECC0 as its receiver without checking.
// That is reproduced as written.
//
// Both handles are twenty bytes and both are released, the second one first.
// The record each handle resolves to sits at its +0x08.
//
// The SEH frame is the pair of handles' cleanup and is not reproduced.
// ---------------------------------------------------------------------------
int CompareAttributeRank_7ae450(void* left, void* right) {
    const int which = static_cast<int>(CustomHudTexturePacks::Instance().attributeTableIndex);
    void* table = nullptr;
    if (which >= 0 && which < 2) {
        table = static_cast<unsigned char*>(
                    At<void*>(NFS_OBJ(bss_0091CF90, .field_00),
                              0x10 + 4u * static_cast<unsigned>(which))) +
                0x414;
    }

    LookupRecordFn* const lookup = ::nfs::CodeAt<LookupRecordFn>(0x0056ecc0);
    OpenHandleFn* const open = ::nfs::CodeAt<OpenHandleFn>(0x0051e1a0);

    unsigned char first[0x14];
    void* found = lookup(table, At<void*>(left, 0x08));
    open(first, At<void*>(found, 0x04), 0, 0);

    unsigned char second[0x14];
    found = lookup(table, At<void*>(right, 0x08));
    open(second, At<void*>(found, 0x04), 0, 0);

    const int answer =
        At<unsigned char>(At<void*>(first, 0x08), 0x59) >
                At<unsigned char>(At<void*>(second, 0x08), 0x59)
            ? 1
            : 0;

    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(second));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(first));
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ae450, nfs::frontend::CompareAttributeRank_7ae450);
NFS_DIAGNOSTIC_CODE(0x007ae450, nfs::frontend::CompareAttributeRank_7ae450);
