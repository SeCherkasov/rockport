#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// TestFlagBit, EA library unit 03.

namespace nfs::sweep04 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// Pointer/index lookups (0x007A4CD0, 0x007A4D10, 0x00766130, 0x007698A0,
// 0x0078AF30, 0x00767790).
// ---------------------------------------------------------------------------

// Shared prefix of 0x007A4CD0 and 0x007A4D10: both key off a byte stored two
// pointers deep (self -> self[4] -> +0x10) and hand it to the table lookup
// at 0x0056F100 against a base 0x414 bytes into a second global structure.
namespace {
void* LookupRecordTable_7a4xxx(void* self) {
    void* const record = At<void*>(self, 0x4u);
    unsigned char const key = At<unsigned char>(record, 0x10u);
    void* const root = NFS_OBJ(bss_0091CF90, .field_00);
    void* const table_owner = At<void*>(root, 0x10u);
    void* const base = static_cast<unsigned char*>(table_owner) + 0x414u;
    using LookupFn = void* NFS_THISCALL(void*, unsigned);
    return ::nfs::CodeAt<LookupFn>(0x0056f100u)(base, key);
}
}  // namespace

// 0x007A4CD0. Tests bit `index` of the looked-up record's dword at +0x134.
bool NFS_THISCALL TestFlagBit_7a4cd0(void* self, unsigned index) {
    void* const result = LookupRecordTable_7a4xxx(self);
    unsigned const bit = 1u << (index & 0x1fu);
    return (At<unsigned>(result, 0x134u) & bit) != 0u;
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x007a4cd0, nfs::sweep04::TestFlagBit_7a4cd0);
NFS_DIAGNOSTIC_CODE(0x007a4cd0, nfs::sweep04::TestFlagBit_7a4cd0);
