#include "game/containers/link_membership_registry.h"
#include "game/attrib/instances/attrib.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/database/race_database.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
void* GetGlobalPursuitLevelAttrib();
}  // namespace nfs::attrib



// Four small bodies with one thing in common: each asks the database for a
// single attribute and then does something short with the answer. They are not
// otherwise related, and none is large enough to sit in a file of its own.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// The attribute, or the shared default of that width.
inline const void* Attribute(void* owner, unsigned key, unsigned size) {
    if (void* const value = GetValuePtr(owner, key, 0)) {
        return value;
    }
    return DefaultValuePtr(size);
}

// Two and four bytes into a buffer whose type is the caller's business. The
// copy is a byte copy, so no later load has to be told what was written; at
// -O3 each is a single store.
inline void PutHalf(unsigned char* at, unsigned short value) {
    __builtin_memcpy(at, &value, sizeof value);
}

inline void PutWord(unsigned char* at, unsigned value) {
    __builtin_memcpy(at, &value, sizeof value);
}

// bind.cpp: HandleBind<Bind_407630>, file-local, so reached by address.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* source,
                                              unsigned unknown_0c,
                                              void* unknown_00);

// 0x00419910 -- the owner of the array 0x00419A40 walks. Not restored yet;
// cdecl, no arguments, and a null answer is an ordinary one.
using OwnerFn = void*();

// 0x00486130 and 0x00480F90 -- the pair 0x0066AEE0 chooses between. Both
// cdecl with one argument, both with their answer thrown away.

}  // namespace

// 0x5E35D0  key 0x6CE23062
//
// Packs the list at 0x24 into the caller's buffer and answers how many bytes
// it wrote. The count at 0x20 goes down first as a word of its own, and then
// each of the count records contributes eight bytes: the half-word of its
// attribute, the constant four as a half-word, and the word at 0x18 of the
// record. The records are 0x1C apart.
//
// The count is re-read from the object on every turn (0x005E362F), which is
// why it is not held in a local across the loop.
unsigned NFS_THISCALL PackRecordWords_5e35d0(const void* self,
                                             unsigned char* out) {
    auto* const race_database = static_cast<const ::nfs::race::RaceDatabase*>(self);
    unsigned char* cursor = out;
    PutWord(cursor, race_database->binCount);
    cursor += 4;

    unsigned index = 0;
    unsigned offset = 0;
    while (index < race_database->binCount) {
        void* const record =
            static_cast<unsigned char*>(At<void*>(self, 0x24)) + offset;
        const void* const value = Attribute(record, 0x6ce23062u, 4);

        PutHalf(cursor, *static_cast<const unsigned short*>(value));
        PutHalf(cursor + 2, 4);
        PutWord(cursor + 4, At<unsigned>(At<void*>(self, 0x24), offset + 0x18));
        cursor += 8;

        ++index;
        offset += 0x1c;
    }

    return static_cast<unsigned>(cursor - out);
}

// 0x66AEE0  key 0xE9D83D0C
//
// Brings bit nought of the byte at 0xDA to the state asked for, and calls one
// of two functions on the sub-object at 0x94 as it does so. Already being in
// that state is the whole of the work: the compare at 0x0066AEF0 leaves at
// once.
//
// Turning the bit ON is conditional twice over. The attribute is consulted
// first, and a nought in it means neither the call nor the bit happens --
// the bit is left OFF and the caller is not told. Turning it off is not
// conditional at all.
void NFS_THISCALL ToggleFlagBit_66aee0(void* self, unsigned char wanted) {
    unsigned char* const flags = static_cast<unsigned char*>(self) + 0xda;
    const unsigned char current = static_cast<unsigned char>(*flags & 1);
    if (wanted == current) {
        return;
    }

    void* const subject = static_cast<unsigned char*>(self) + 0x94;
    if (wanted != 0) {
        const void* const allowed = Attribute(
            static_cast<unsigned char*>(self) + 0xa4, 0xe9d83d0cu, 1);
        if (*static_cast<const unsigned char*>(allowed) == 0) {
            return;
        }
        ::nfs::containers::LinkMembershipRegistry::Insert(subject);
        *flags = static_cast<unsigned char>(*flags | 0x01);
    } else {
        ::nfs::containers::LinkMembershipRegistry::RemoveFirst(subject);
        *flags = static_cast<unsigned char>(*flags & 0xfe);
    }
}

// 0x66BB80  key 0xB1669F64
//
// Whether both of two numbers in the record named by the attribute are above
// nought. The attribute is a twelve-byte reference; a handle is bound on it
// and the two numbers are read four and sixteen bytes into the record the
// handle carries.
//
// Both tests are `fcomp` against the constant at 0x00890968, which is nought,
// followed by `test ah,0x41` and `jne` (0x0066BBC2 and 0x0066BBD2). That mask
// takes C3 and C0, and the branch is on zero rather than on parity: only
// "greater" leaves both bits clear, so the answer is yes for a strictly
// greater number and no for equal, less, and unordered alike. `> 0.0f` in C++
// answers the same on all four, not-a-number included.
unsigned char BothPositive_66bb80(void* owner) {
    const void* const reference = Attribute(owner, 0xb1669f64u, 0xc);

    CollectionHandle handle;
    CodeAt<BindFn>(0x00407630u)(&handle, const_cast<void*>(reference), 0,
                                nullptr);
    const void* const record = reinterpret_cast<const void*>(handle.base);
    const unsigned char answer = static_cast<unsigned char>(
        At<float>(record, 0x04) > 0.0f && At<float>(record, 0x10) > 0.0f);

    HandleRelease(&handle);
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);
using HashStringFn = decltype(::nfs::HashString);

// 0x419A40
//
// Whether any entry of the owner's array carries the name given. The
// comparison is between hashes, not between strings, and both sides go
// through the same hash: the caller's name once, each entry's string once per
// turn.
//
// Two details of the walk are the original's and not an accident. The count is
// asked for afresh on every turn (0x0041A7B, 0x00419AB8), and an index that
// has run past it does not stop the walk -- it reads the shared default record
// instead (0x00419A8C), whose string pointer is null and whose name is
// therefore the empty string at 0x00890978. That same substitution covers an
// entry with no string of its own.
//
// Entries are 0x18 apart and start eight bytes into the array object.
unsigned char IsValidPursuitCarName(const char* name) {
    void* const owner = ::nfs::Named<OwnerFn>(&::nfs::attrib::GetGlobalPursuitLevelAttrib)();
    if (owner == nullptr) {
        return 0;
    }

    const unsigned wanted = ::nfs::Named<HashStringFn>(&::nfs::HashString)(name);

    unsigned index = 0;
    unsigned offset = 0;
    while (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(At<Array*>(owner,
                                                                   0x08))) {
        Array* const array = At<Array*>(owner, 0x08);
        const void* entry;
        if (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(array)) {
            entry = reinterpret_cast<unsigned char*>(array) + offset + 8;
        } else {
            entry = DefaultValuePtr(0x18);
        }

        const char* text = At<const char*>(entry, 0x0c);
        if (text == nullptr) {
            text = reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));
        }
        if (wanted == ::nfs::Named<HashStringFn>(&::nfs::HashString)(text)) {
            return 1;
        }

        ++index;
        offset += 0x18;
    }

    return 0;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e35d0, nfs::attrib::PackRecordWords_5e35d0);
NFS_DIAGNOSTIC_CODE(0x005e35d0, nfs::attrib::PackRecordWords_5e35d0);
NFS_BIND_CODE(0x0066aee0, nfs::attrib::ToggleFlagBit_66aee0);
NFS_DIAGNOSTIC_CODE(0x0066aee0, nfs::attrib::ToggleFlagBit_66aee0);
NFS_BIND_CODE(0x0066bb80, nfs::attrib::BothPositive_66bb80);
NFS_DIAGNOSTIC_CODE(0x0066bb80, nfs::attrib::BothPositive_66bb80);
NFS_BIND_CODE(0x00419a40, nfs::attrib::IsValidPursuitCarName);
NFS_DIAGNOSTIC_CODE(0x00419a40, nfs::attrib::IsValidPursuitCarName);
