#include "game/string/string.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// Two small readers that each ask the database for one attribute and do one
// thing with the answer. All three take the shared block of zeros when the
// attribute is missing, so none of them can hand back a null.

namespace nfs::attrib {
namespace {

// 0x00454810 and 0x006269B0, both ours. The first is thiscall with two stack
// arguments, the second cdecl with one.
using DefaultValueFn = void*(unsigned size);

// 0x00460C50 and 0x00460BF0, both ours (string). Cdecl, one stack argument.
using StringHashFn = unsigned(const char* text);

inline const void* Attribute(void* owner, unsigned key, int index,
                             unsigned size) {
    if (void* const value =
            static_cast<const CollectionHandle*>(owner)->ValuePointer(key, index)) {
        return value;
    }
    return ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(size);
}

}  // namespace

// 0x005DCFA0, key 0xBAF89280.
//
// One word of an indexed attribute. The owner never appears in the body: the
// original walks straight into Attrib_GetValuePtr with ecx as it found it, so
// this is thiscall with one stack argument and `ret 0x4`, and the index is the
// only thing on the stack.
unsigned NFS_THISCALL ReadIndexedWord_5dcfa0(void* owner, int index) {
    return *static_cast<const unsigned*>(
        Attribute(owner, 0xbaf89280u, index, 4));
}

// 0x005DD2A0, key 0xBEAB64C5.
//
// The hash of a name the attribute holds. The owner here is four bytes into
// the object -- `add ecx,0x4` at 0x005DD2A7 -- so the object carries its
// handle at four, the way every record in this band does.
//
// An empty name and an absent one are the same answer: the length is asked for
// before the hash (0x005DD2C5) and nought there means nought back, without
// hashing. No stack arguments, bare `ret`.
unsigned NFS_THISCALL GRacerInfo_ChooseRacerName(void* self) {
    void* const owner = static_cast<unsigned char*>(self) + 4;
    const char* const name =
        *static_cast<const char* const*>(Attribute(owner, 0xbeab64c5u, 0, 4));

    if (name == nullptr || ::nfs::str::Length(name) == 0) {
        return 0;
    }
    return ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005dcfa0, nfs::attrib::ReadIndexedWord_5dcfa0);
NFS_DIAGNOSTIC_CODE(0x005dcfa0, nfs::attrib::ReadIndexedWord_5dcfa0);
NFS_BIND_CODE(0x005dd2a0, nfs::attrib::GRacerInfo_ChooseRacerName);
NFS_DIAGNOSTIC_CODE(0x005dd2a0, nfs::attrib::GRacerInfo_ChooseRacerName);
