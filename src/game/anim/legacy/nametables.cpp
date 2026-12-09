#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL FindKey_48eb40(void* self, unsigned key);
}  // namespace nfs::audio



// Clear, Dump, Find, Lookup and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004A0E60, 94 bytes. Looks the half-word key up (0x0048EB40, thiscall,
// `ret 0x4`, the key by value); a found entry copies its value out: more
// than four bytes (+0x2) are copied from the block at +0x4 (`rep movsd`,
// then `rep movsb`), four or fewer are the word at +0x4 itself. Answers
// whether it was found. Thiscall, `ret 0x8`.
using Lookup4a0e60FindFn = void* NFS_THISCALL(void* self, unsigned key);

bool NFS_THISCALL Lookup_4a0e60(void* self, unsigned key, void* out) {
    unsigned char* const entry =
        static_cast<unsigned char*>(::nfs::Named<Lookup4a0e60FindFn>(&::nfs::audio::FindKey_48eb40)(self, static_cast<unsigned short>(key)));
    if (entry == nullptr) {
        return false;
    }
    const unsigned size = At<unsigned short>(entry, 0x2);
    if (size > 4u) {
        ::nfs::CopyBlock(out, At<void*>(entry, 0x4), size);
    } else {
        *static_cast<unsigned*>(out) = At<unsigned>(entry, 0x4);
    }
    return true;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// The debug printer at 0x00492070, cdecl, format first.
using PrintFn = void(const char* format, ...);

}  // namespace

// 0x004A1170, 94 bytes. Prints the table at +0x8 + index * 4 (format
// 0x00895F20) and then each of its (slot, value) pairs (format 0x00895F10,
// the value widened to double), storing each value word into the out
// array at its slot. The pair count is the table's first word. Thiscall,
// `ret 0x8`.
void NFS_THISCALL Dump_4a1170(void* self, unsigned index, unsigned* out) {
    unsigned* const table = At<unsigned*>(self, 0x8 + index * 4u);
    PrintFn* const print = ::nfs::CodeAt<PrintFn>(0x00492070u);
    print(reinterpret_cast<const char*>(NFS_AT(rdata_00895F20)), table);
    unsigned* cursor = table + 1;
    unsigned* const end = cursor + table[0] * 2u;
    while (cursor < end) {
        print(reinterpret_cast<const char*>(NFS_AT(rdata_00895F10)), cursor[0],
              static_cast<double>(At<float>(cursor, 0x4)));
        out[cursor[0]] = cursor[1];
        cursor += 2;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a0e60, nfs::audio::Lookup_4a0e60);
NFS_DIAGNOSTIC_CODE(0x004a0e60, nfs::audio::Lookup_4a0e60);
NFS_BIND_CODE(0x004a1170, nfs::audio::Dump_4a1170);
NFS_DIAGNOSTIC_CODE(0x004a1170, nfs::audio::Dump_4a1170);
