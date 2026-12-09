#include "game/world/roads/current_track.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Seven readers that own the handle they read through.
//
// The shape is one and the same. A CollectionHandle is opened on the stack,
// bound by name through one of the two lookups bind.cpp already carries, asked
// for a single attribute, and released before the answer leaves. The attribute
// is fetched with the handle itself as the owner -- not with the collection
// behind it -- exactly as readers.cpp does, and a missing one falls back on
// the shared default of the same width.
//
// Two things about that order are load-bearing and are written out rather than
// left to the optimiser. The value is read out of the database and put in a
// local BEFORE HandleRelease is called, because release is what makes the
// collection unreachable. And the handle is released on both ways out,
// including the one where the bind found no collection at all.
//
// What the originals also carry, and what is deliberately not reproduced, is
// the MSVC 7.1 exception frame around each of them: the `push -1`, the scope
// table, the fs:0 link and the state word that counts up and down across the
// releases. The module is built -fno-exceptions and there is nothing here that
// can throw, so the frame has no work to do; readers.cpp, bind.cpp, create.cpp
// and typehandlers.cpp all drop it for the same reason.
//
// The two lookups are file-local template instantiations in bind.cpp, so they
// are reached by address rather than by name, and with CodeAt: our own body is
// what stands there.

namespace nfs::attrib {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
inline T At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

using BindMilestoneFn = CollectionHandle* NFS_THISCALL(
    CollectionHandle*, unsigned, unsigned, void*);

void BindMilestoneCollection(CollectionHandle* handle, unsigned key) {
    CodeAt<BindMilestoneFn>(0x005e2650u)(handle, key, 0, nullptr);
}

void BindGameplayCollection(CollectionHandle* handle, unsigned key) {
    CollectionHandle::BindGameplay(handle, key);
}

// The attribute of that width, or the shared default when the handle has not
// got it. The owner is the handle.
inline const void* Attribute(CollectionHandle* handle, unsigned key,
                             unsigned size) {
    if (void* const value = GetValuePtr(handle, key, 0)) {
        return value;
    }
    return DefaultValuePtr(size);
}

// 0x5E54F0 and 0x5E56C0 are the same body twice over, differing only in the
// address of their scope table. The attribute is a signed word and the answer
// is that word as a number: `fild` at 0x005E5547 reads it, `fstp DWORD PTR
// [esp]` at 0x005E5555 puts it down at four bytes, and `fld DWORD PTR [esp]`
// picks it back up after the release. Four bytes is the rounding, and naming
// the type is not enough to make GCC perform it at -O3, so the slot is
// spelled out. With no collection the answer is the constant at 0x00890968,
// which is nought.
inline float ReadScaledCount(const void* self) {
    CollectionHandle handle;
    CollectionHandle::BindGameplay(&handle, At<unsigned>(self, 0x04));
    if (handle.collection == nullptr) {
        HandleRelease(&handle);
        return 0.0f;
    }
    const int count = *static_cast<const int*>(
        Attribute(&handle, 0x8e1904c7u, 4));
    volatile float slot = static_cast<float>(count);
    const float answer = slot;
    HandleRelease(&handle);
    return answer;
}

// 0x5E55A0 and 0x5E5770 likewise, save that the word comes back untouched and
// that they do not bind the same way: one takes the name out of the object's
// first word and looks it up in the class 0x5E2650 stands for, the other takes
// it from the second word and the class 0x5E2580 stands for.
template <auto Bind, unsigned NameOffset>
inline unsigned ReadKeyedWord(const void* self) {
    CollectionHandle handle;
    Bind(&handle, At<unsigned>(self, NameOffset));
    unsigned answer = 0;
    if (handle.collection != nullptr) {
        answer = *static_cast<const unsigned*>(
            Attribute(&handle, 0xdb89ab5cu, 4));
    }
    HandleRelease(&handle);
    return answer;
}

}  // namespace

// 0x5E54F0  key 0x8E1904C7
float NFS_THISCALL GMilestone_GetBounty(const void* self) {
    return ReadScaledCount(self);
}

// 0x5E56C0  key 0x8E1904C7 -- byte for byte the same as 0x5E54F0.
float NFS_THISCALL GSpeedTrap_GetBounty(const void* self) {
    return ReadScaledCount(self);
}

// 0x5E55A0  key 0xDB89AB5C
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void* self) {
    return ReadKeyedWord<BindMilestoneCollection, 0x00u>(self);
}

// 0x5E5770  key 0xDB89AB5C
unsigned NFS_THISCALL ReadKeyedWord_5e5770(const void* self) {
    return ReadKeyedWord<BindGameplayCollection, 0x04u>(self);
}

// 0x5E47C0  key 0xDB89AB5C, one of a numbered list
//
// The name comes out of the array at 0xB8 whose length is the word at 0xB4;
// the comparison at 0x005E47E2 is `jae`, so the index is unsigned and one past
// the end binds the name nought rather than reading past the array.
//
// Unlike the four above, this one asks for the attribute whether or not the
// bind found a collection: 0x005E4812 is not guarded. A handle bound to
// nothing answers out of the default record, which is what the fallback at
// 0x005E481D then supplies again -- both are the shared zero, so the answer is
// nought either way, but the call is made and is reproduced here.
unsigned NFS_THISCALL ReadListedWord_5e47c0(const void* self, unsigned index) {
    const unsigned count = At<unsigned>(self, 0xb4);
    const unsigned name =
        index < count ? At<unsigned>(self, 0xb8 + index * 4) : 0u;
    CollectionHandle handle;
    CollectionHandle::BindGameplay(&handle, name);
    const unsigned answer =
        *static_cast<const unsigned*>(Attribute(&handle, 0xdb89ab5cu, 4));
    HandleRelease(&handle);
    return answer;
}

// 0x5E3800
//
// Whether two collections are the same one. The handle it is given names the
// second; the first is the fixed name 0x022EB0EE. Both are bound in the class
// 0x5E2580 stands for and both are asked for their own collection key, and the
// answer is whether the two keys are equal.
//
// The convention is not thiscall even though the caller's ecx is live: the
// first thing the body does is overwrite ecx from the stack slot at 0x005E3818,
// so the handle arrives as an ordinary argument and the four bytes come off
// inside (`ret 0x4`).
//
// The releases go in the reverse order of the binds, which is what the scope
// state word at 0x005E3850 and 0x005E386B counts out.
unsigned char NFS_STDCALL SameCollection_5e3800(CollectionHandle* other) {
    const unsigned other_key = HandleGetParentCollectionKey(other);

    CollectionHandle fixed;
    CollectionHandle::BindGameplay(&fixed, 0x022eb0eeu);
    CollectionHandle named;
    CollectionHandle::BindGameplay(&named, other_key);

    const unsigned left = HandleGetCollectionKey(&named);
    const unsigned right = HandleGetCollectionKey(&fixed);

    HandleRelease(&named);
    HandleRelease(&fixed);
    return static_cast<unsigned char>(left == right);
}

// 0x5E4CF0
//
// The collection name this object should be read under, remembered in the
// object once it has been worked out.
//
// The word at 0x11C is asked about first: if a collection is bound under it,
// that word is the answer and nothing else happens. Otherwise the name is one
// of the two at 0x10C and 0x108, chosen by the flag at 0x110 -- and if THAT
// name binds nothing either, the name is built instead out of the string
// sixty-four bytes into whatever the pointer at 0x009A3A20 leads to, hashed
// case-insensitively, and written back to 0x108.
//
// The buffer the name is formatted into is thirty-two bytes: the frame runs
// from the exception record down and the two handles take the twenty bytes
// each below it, leaving 0x20 for the text (see the `lea` at 0x005E4D95
// against the `sub esp,0x48` at 0x005E4D05).
unsigned NFS_THISCALL ResolveCollectionName_5e4cf0(void* self) {
    CollectionHandle current;
    CollectionHandle::BindGameplay(&current, At<unsigned>(self, 0x11c));
    if (current.collection != nullptr) {
        const unsigned answer = At<unsigned>(self, 0x11c);
        HandleRelease(&current);
        return answer;
    }

    unsigned name = At<unsigned char>(self, 0x110) != 0
                        ? At<unsigned>(self, 0x10c)
                        : At<unsigned>(self, 0x108);

    CollectionHandle chosen;
    CollectionHandle::BindGameplay(&chosen, name);
    if (chosen.collection == nullptr) {
        char text[0x20];
        str::Format(text, Text(NFS_AT(rdata_008A3A14)),  // "career_start_%s"
                    ::nfs::world::CurrentTrackRecord()->Name());
        name = HashStringLower(text);
        StoreWord(self, 0x108, name);
    }

    HandleRelease(&chosen);
    HandleRelease(&current);
    return name;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e54f0, nfs::attrib::GMilestone_GetBounty);
NFS_DIAGNOSTIC_CODE(0x005e54f0, nfs::attrib::GMilestone_GetBounty);
NFS_BIND_CODE(0x005e56c0, nfs::attrib::GSpeedTrap_GetBounty);
NFS_DIAGNOSTIC_CODE(0x005e56c0, nfs::attrib::GSpeedTrap_GetBounty);
NFS_BIND_CODE(0x005e55a0, nfs::attrib::GMilestone_GetLocalizationTag);
NFS_DIAGNOSTIC_CODE(0x005e55a0, nfs::attrib::GMilestone_GetLocalizationTag);
NFS_BIND_CODE(0x005e5770, nfs::attrib::ReadKeyedWord_5e5770);
NFS_DIAGNOSTIC_CODE(0x005e5770, nfs::attrib::ReadKeyedWord_5e5770);
NFS_BIND_CODE(0x005e47c0, nfs::attrib::ReadListedWord_5e47c0);
NFS_DIAGNOSTIC_CODE(0x005e47c0, nfs::attrib::ReadListedWord_5e47c0);
NFS_BIND_CODE(0x005e3800, nfs::attrib::SameCollection_5e3800);
NFS_DIAGNOSTIC_CODE(0x005e3800, nfs::attrib::SameCollection_5e3800);
NFS_BIND_CODE(0x005e4cf0, nfs::attrib::ResolveCollectionName_5e4cf0);
NFS_DIAGNOSTIC_CODE(0x005e4cf0, nfs::attrib::ResolveCollectionName_5e4cf0);
