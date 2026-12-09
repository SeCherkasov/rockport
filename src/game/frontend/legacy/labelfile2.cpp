#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/text/fewidestring.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL AssignCell_5be3e0(void* self, unsigned key, int index, const void* source);
void NFS_THISCALL Reserve_5baa70(void* self, unsigned size);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// Belongs next to frontend/labelfile.cpp: the record that file's '[LABEL]'
// branch adds through 0x005C0D00.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Records of the table: stride 0x1C, array at self+0x24, count at +0x18.
constexpr unsigned kRecord = 0x1c;

inline unsigned char* RecordAt(void* self, unsigned index) {
    return At<unsigned char*>(self, 0x24) + index * kRecord;
}

}  // namespace

// 0x005B66C0: free what the slot holds and put a copy of the source there.
// The source arrives in esi and the slot in edi, nothing on the stack, bare
// `ret`; the answer is not read (0x005C0DDD overwrites eax).
NFS_PASS_ESI_EDI_CDECL_R(0, void, CopyText_5b66c0,
                         ([[maybe_unused]] const char* source,
                          [[maybe_unused]] void** slot),
                         0x005b66c0u)

namespace {

// 0x005AF1C0 (ours, string/string.cpp): uppercase hash, cdecl, one word.
using AddLabel5c0d00HashFn = unsigned(const char* text);
// 0x005BE3E0 (ours): assign to the record with that key, thiscall, `ret 0xC`;
// the answer is al, tested with `test al,al` at 0x005C0D3D.
using AddLabel5c0d00AssignFn = bool NFS_THISCALL(void* self, unsigned key,
                                                 int index, const void* text);
// 0x005BAA70 (ours): grow the record array, thiscall, `ret 0x4`.
using AddLabel5c0d00ReserveFn = void NFS_THISCALL(void* self, unsigned size);
// 0x00652AD0 (ours): the allocator, cdecl, one word.
using AddLabel5c0d00ElementFn = void NFS_THISCALL(void* element);

}  // namespace

// 0x005C0D00, 284 bytes. Add a label: thiscall, three stack words (the name,
// the cell index and the text), `ret 0xC`; the one caller 0x005C0E20 does not
// read eax. The EH frame (0x008744AB, state at F+0x14) only unwinds.
//
// 0x005C0D16..0x005C0D3F: the name is hashed and handed with the index and
//   the text to 0x005BE3E0; a record with that key already there ends it.
// 0x005C0D45..0x005C0D53: a full array (+0x18 equal to +0x1C) grows by 0x40.
// 0x005C0D5A..0x005C0D9C: an array of self+0x0 eight-byte cells, counted in
//   front (`[eax] = edi`) and built by 0x007C90A0 with 0x005B9170/0x005B3230,
//   goes to the new record's +0x18; a failed allocation leaves null there.
// 0x005C0DA0..0x005C0DBD: the cell at the index gets the text.
// 0x005C0DC2..0x005C0DE8: with the byte at +0x14 set, the record's +0x0 takes
//   a copy of the name and +0x14 its hash.
// 0x005C0DEB..0x005C0E04: +0x14 takes the key, the count goes up and the byte
//   at +0x20 is cleared.
void NFS_THISCALL AddLabel_5c0d00(void* self, const char* name, int index,
                                  void* text) {
    const unsigned key =
        ::nfs::Named<AddLabel5c0d00HashFn>(&::nfs::str::HashUpperUnsigned)(name);
    if (::nfs::Named<AddLabel5c0d00AssignFn>(&::nfs::frontend::AssignCell_5be3e0)(self, key, index,
                                                            text)) {
        return;
    }

    const unsigned used = At<unsigned>(self, 0x18);
    if (used == At<unsigned>(self, 0x1c)) {
        ::nfs::Named<AddLabel5c0d00ReserveFn>(&::nfs::frontend::Reserve_5baa70)(self, used + 0x40);
    }

    const unsigned count = At<unsigned>(self, 0x0);
    void* const block =
        ::nfs::memory::runtime::Allocate(count * 8 + 4);
    void* cells = nullptr;
    if (block != nullptr) {
        At<unsigned>(block, 0x0) = count;
        cells = static_cast<unsigned char*>(block) + 4;
        ::nfs::array::ConstructElements(
            cells, 8, static_cast<int>(count),
            reinterpret_cast<AddLabel5c0d00ElementFn*>(
                &::nfs::frontend::FEWideString::InitializeStorage),
            reinterpret_cast<AddLabel5c0d00ElementFn*>(
                &::nfs::frontend::FEWideString::DestroyStorage));
    }
    At<void*>(RecordAt(self, At<unsigned>(self, 0x18)), 0x18) = cells;

    unsigned char* const row =
        At<unsigned char*>(RecordAt(self, At<unsigned>(self, 0x18)), 0x18);
    reinterpret_cast<::nfs::frontend::FEWideString*>(row + index * 8)->AssignHolder(
        static_cast<const unsigned short* const*>(text));

    if (At<unsigned char>(self, 0x14) != 0) {
        unsigned char* const record =
            RecordAt(self, At<unsigned>(self, 0x18));
        CopyText_5b66c0(name, reinterpret_cast<void**>(record));
        At<unsigned>(record, 0x14) =
            ::nfs::Named<AddLabel5c0d00HashFn>(&::nfs::str::HashUpperUnsigned)(
                At<const char*>(record, 0x0));
    }

    At<unsigned>(RecordAt(self, At<unsigned>(self, 0x18)), 0x14) = key;
    At<unsigned>(self, 0x18) = At<unsigned>(self, 0x18) + 1;
    At<unsigned char>(self, 0x20) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c0d00, nfs::frontend::AddLabel_5c0d00);
NFS_DIAGNOSTIC_CODE(0x005c0d00, nfs::frontend::AddLabel_5c0d00);
