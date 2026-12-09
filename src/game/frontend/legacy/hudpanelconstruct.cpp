#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a14d0.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str



// 0x00589600, 201 bytes, thiscall, `ret 0x10` -- `this` in ecx (`mov esi,ecx`
// at 0x00589619) and four stack words. Sixteen callers, all of them in the
// 0x00520310..0x00537640 band, and every one of them is a constructor of its
// own: this is the base each of them builds first. It answers `this`
// (`mov eax,esi` at 0x005896B8).
//
// The head is an SEH frame -- `push -1; push 0x872378; mov fs:0,esp` at
// 0x00589600 -- and the slot at [esp+0x18] that 0x0058969E zeroes is its
// state, not a field of the object. The module is built without exceptions and
// the allocator traps rather than throwing, so the frame is not reproduced;
// this follows the note already standing in attrib/create.cpp.
//
// The four stack words are read at 0x00589663, 0x00589667, 0x00589698 and
// 0x0058961F -- [esp+0x20], [esp+0x28], [esp+0x24] and [esp+0x2c] past seven
// pushes, which is the first, third, second and fourth in that order. The
// first and third become self+0x184 and self+0x188, the fourth is taken as a
// byte into self+0x28, and the second is a name.
//
// Two of the words the body writes are not zero, and both are float bit
// patterns: 0xC38A0000 is -276.0f into self+0x1C and 0xC1200000 is -10.0f into
// self+0x20. They are written the way the original writes them, four bytes at
// a time, because the fields are read as floats elsewhere and a typed store
// would let the compiler assume the two cannot be the same place.
//
// The vtable is 0x008A14D0.
//
// Two `rep stos DWORD` of 0x27 words each clear self+0xE8 and self+0x4C -- the
// word form, so FillWords and not a byte fill. The second block is the name
// buffer: when the second argument is not null bStrNCpy copies at most 0x9B
// bytes into it. 0x9B is one less than 0x27 words, so the copy cannot reach
// the last byte of the block, and the block was zeroed just above.
namespace nfs::frontend {
namespace {

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x00460CA0: bStrNCpy. cdecl, bare `ret`, three stack words. Ours as
// nfs::str::CopyN.
using CopyNFn = char*(char* destination, const char* source, unsigned count);

}  // namespace

void* NFS_THISCALL ConstructHudPanel_589600(void* self, void* first,
                                            const char* name, void* third,
                                            unsigned char fourth) {
    auto* const panel = static_cast<::nfs::frontend::Class_008A14D0*>(self);
    ::nfs::StoreWord(self, 0x0c, 0u);
    ::nfs::StoreWord(self, 0x10, 0u);
    ::nfs::StoreWord(self, 0x14, 0u);
    ::nfs::StoreWord(self, 0x18, 0u);
    ::nfs::StoreWord(self, 0x1c, 0xc38a0000u);
    ::nfs::StoreWord(self, 0x20, 0xc1200000u);
    ::nfs::StoreWord(self, 0x24, 0u);
    panel->field_28 = fourth;
    panel->field_29 = 0u;
    panel->field_2a = 0u;
    ::nfs::StoreWord(self, 0x2c, 0u);
    ::nfs::StoreWord(self, 0x30, 0u);
    ::nfs::StoreWord(self, 0x34, 0u);
    ::nfs::StoreWord(self, 0x38, 0u);
    ::nfs::StoreWord(self, 0x3c, 0u);
    ::nfs::StoreWord(self, 0x40, 0u);
    ::nfs::StoreWord(self, 0x44, 0u);
    ::nfs::StoreWord(self, 0x48, 0u);

    panel->field_184 = first;
    panel->field_188 = third;

    ::nfs::StoreWord(self, 0x0, NFS_AT(rdata_008A1490, 0x40));

    ::nfs::FillWords(Field(self, 0xe8), 0u, 0x27);

    char* const text = static_cast<char*>(Field(self, 0x4c));
    ::nfs::FillWords(text, 0u, 0x27);
    if (name != nullptr) {
        ::nfs::Named<CopyNFn>(&::nfs::str::CopyN)(text, name, 0x9b);
    }

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589600, nfs::frontend::ConstructHudPanel_589600);
NFS_DIAGNOSTIC_CODE(0x00589600, nfs::frontend::ConstructHudPanel_589600);
