#include "core/original_data/shared/text_tokens.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddEntry_5b9110(void* self, const char* name, unsigned kind);
void* NFS_THISCALL FindByName_5b2d10(void* self, const char* name);
}  // namespace nfs::frontend


// ---------------------------------------------------------------------------
// 0x005BF940 -- fill a fresh widget registry with the twelve prototypes the
// front end knows how to build. This in ecx, nothing on the stack, bare `ret`,
// and it leaves 1 in al: the body ends `inc DWORD PTR [ebx+0x4]; pop edi;
// mov al,0x1`, so the answer is `true` and the function is not void. Its one
// caller, 0x005C12F0, overwrites eax with esi immediately after the call and
// never looks -- but al is written for a caller to read, and declaring the
// replacement void would leave whatever our own code last put there.
//
// The registry -- the object in ecx -- is three words:
//
//     +0x04  how many prototypes are in it
//     +0x08  the head of the list
//     +0x0C  a cursor: the prototype most recently added
//
// and each prototype links through +0x04 (next) and +0x08 (previous), with the
// number that names its kind at +0x24.
//
// Twelve blocks, all built the same way: bump the count, call one of three
// makers with the prototype's name, write the kind, splice the result in after
// the cursor. Only two things break the pattern, and both are transcribed as
// they stand rather than tidied:
//
//   * the count is bumped before every prototype except the first, and once
//     more on the way out. Twelve prototypes, twelve increments, but the first
//     object is spliced in while the count still reads zero;
//   * `mov ecx,ebx` stands before every maker call, reloading the registry
//     into ecx. None of the three makers reads ecx -- 0x005BF620 takes its
//     name from [esp+0xC], 0x005BF360 and 0x005BF710 likewise -- so this is
//     dead scheduling, and the makers are called here as the stdcall functions
//     their `ret 0x4` says they are.
//
// The splice reads the cursor, hangs the new object off it (or off the head,
// when the cursor is null), and then asks whether the cursor still holds what
// it held before making the new object the cursor. That question always
// answers yes on the paths the disassembler shows, but it is a re-read of
// [ebx+0xC] after four stores through pointers that could name it, so it is
// written out rather than folded away.
//
// Two of the twelve carry fields, and those two are the reason this body is
// as long as it is. Each field is registered with 0x005B9110, then found again
// by name with 0x005B2D10, its old block freed, a new block of the field's own
// recorded size taken, and the default copied in from a staging area in the
// frame.
//
//   * "CBV Image" gets four fields of kind 6, and the staging area is four
//     whole words of 0xFF -- the four channels of an opaque white, one word
//     apiece rather than four bytes;
//   * "Anim Image" gets one field of kind 1, and the staging area is one word
//     of zero written at the low end of the same frame. The three words above
//     it are the tail of "CBV Image"'s staging, still holding 0xFF: nothing
//     between the two blocks writes into that part of the frame, since every
//     call in between pushes below it. A field wider than its own default
//     would read on into them, which is why the twenty bytes are kept here as
//     one array instead of a lone word -- splitting them would send that read
//     somewhere else entirely.
//
// The field object is taken as it comes: 0x005B2D10 answers null when the name
// is not in the list, and the original dereferences the answer without asking.
// Field layout, read from the two loops: +0x18 the recorded size, +0x20 the
// block holding the value.
// ---------------------------------------------------------------------------

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// `rep movsd` plus `rep movsb` for the tail, which is what the original emits
// and what a call to memcpy would put where the original has none.
inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}

// The three makers. Each takes the prototype's name on the stack and takes it
// off itself (`ret 0x4`); each answers the new object.
using MakeFn = void* NFS_STDCALL(const char* name);

// 0x005B9110 -- register one named field on the object in ecx. `ret 0x8`.
using AddFieldFn = void NFS_THISCALL(void* self, const char* name,
                                     unsigned kind);

// 0x005B2D10 -- find a field of the object in ecx by name. `ret 0x4`. Answers
// the field, or null when the list holds no such name.
using GetFieldFn = void* NFS_THISCALL(void* self, const char* name);

// The general heap: 0x00652AD0 takes a block, 0x00652B10 gives one back. Both
// cdecl.

constexpr unsigned kMakeImage = 0x005bf620u;
constexpr unsigned kMakePlain = 0x005bf360u;
constexpr unsigned kMakeMulti = 0x005bf710u;

// Registry.
constexpr unsigned kCountAt = 0x4u;
constexpr unsigned kHeadAt = 0x8u;
constexpr unsigned kCursorAt = 0xcu;

// Prototype.
constexpr unsigned kNextAt = 0x4u;
constexpr unsigned kPrevAt = 0x8u;
constexpr unsigned kKindAt = 0x24u;

// Field.
constexpr unsigned kSizeAt = 0x18u;
constexpr unsigned kValueAt = 0x20u;

// The names of the prototypes, and the names of the fields the two fielded
// ones carry. The field names are read out of globals rather than written in:
// the same words name fields on objects built elsewhere.
const unsigned kChannelNames[4] = {NFS_AT(data_008F579C), NFS_AT(data_008F57A0), NFS_AT(data_008F57A4),
                                       NFS_AT(data_008F57A8)};
constexpr auto kFrameName = NFS_DATA_LOCATION(data_008F57AC);

const char* NameAt(unsigned address) {
    return *reinterpret_cast<const char* const*>(address);
}

// Hang `object` on the list after the cursor, or at the head when there is no
// cursor, and make it the cursor.
void Splice(void* self, void* object) {
    void* const cursor = At<void*>(self, kCursorAt);
    if (cursor != nullptr) {
        void* const next = At<void*>(cursor, kNextAt);
        At<void*>(object, kNextAt) = next;
        if (next != nullptr) {
            At<void*>(next, kPrevAt) = object;
        }
        At<void*>(object, kPrevAt) = cursor;
        At<void*>(cursor, kNextAt) = object;
    } else {
        void* const head = At<void*>(self, kHeadAt);
        At<void*>(object, kNextAt) = head;
        if (head != nullptr) {
            At<void*>(head, kPrevAt) = object;
        }
        At<void*>(object, kPrevAt) = nullptr;
        At<void*>(self, kHeadAt) = object;
    }
    if (At<void*>(self, kCursorAt) == cursor) {
        At<void*>(self, kCursorAt) = object;
    }
}

// Find the named field, drop whatever it holds, and give it a block of its own
// recorded size holding the default from `staging`.
void SeedField(void* object, const char* name, const void* staging) {
    void* const field = ::nfs::Named<GetFieldFn>(&::nfs::frontend::FindByName_5b2d10)(object, name);
    ::nfs::memory::runtime::Release(At<void*>(field, kValueAt));
    const unsigned size = At<unsigned>(field, kSizeAt);
    At<void*>(field, kValueAt) = nullptr;
    if (size != 0u) {
        void* const block = memory::runtime::Allocate(size);
        At<void*>(field, kValueAt) = block;
        CopyForward(block, staging, size);
    }
}

// The eleven blocks that carry no fields: bump the count, make the object,
// write its kind, splice it in.
void AddPlain(void* self, unsigned maker, unsigned nameAddress, unsigned kind) {
    At<unsigned>(self, kCountAt) = At<unsigned>(self, kCountAt) + 1u;
    const char* const name = reinterpret_cast<const char*>(nameAddress);
    void* const object = ::nfs::CodeAt<MakeFn>(maker)(name);
    At<unsigned>(object, kKindAt) = kind;
    Splice(self, object);
}

}  // namespace

bool NFS_THISCALL RegisterWidgetKinds_5bf940(void* self) {
    AddFieldFn* const addField = ::nfs::Named<AddFieldFn>(&::nfs::frontend::AddEntry_5b9110);

    // "Image". The only block whose count is not bumped first.
    {
        void* const object =
            ::nfs::CodeAt<MakeFn>(kMakeImage)(reinterpret_cast<const char*>(NFS_AT(rdata_0089E444)));
        At<unsigned>(object, kKindAt) = 1u;
        Splice(self, object);
    }

    // "CBV Image": four channels of an opaque white, one word apiece.
    unsigned staging[5];
    {
        At<unsigned>(self, kCountAt) = At<unsigned>(self, kCountAt) + 1u;
        void* const object =
            ::nfs::CodeAt<MakeFn>(kMakeImage)(reinterpret_cast<const char*>(NFS_AT(rdata_008A2F30)));
        addField(object, NameAt(kChannelNames[0]), 6u);
        addField(object, NameAt(kChannelNames[1]), 6u);
        addField(object, NameAt(kChannelNames[2]), 6u);
        addField(object, NameAt(kChannelNames[3]), 6u);
        staging[1] = 0xffu;
        staging[2] = 0xffu;
        staging[3] = 0xffu;
        staging[4] = 0xffu;
        SeedField(object, NameAt(kChannelNames[0]), &staging[1]);
        SeedField(object, NameAt(kChannelNames[1]), &staging[1]);
        SeedField(object, NameAt(kChannelNames[2]), &staging[1]);
        SeedField(object, NameAt(kChannelNames[3]), &staging[1]);
        At<unsigned>(object, kKindAt) = 9u;
        Splice(self, object);
    }

    // "Anim Image": one frame number, zero. Its staging word sits one word
    // below the four written just above, and a wider field would read on into
    // them -- which is why they share one array here.
    {
        At<unsigned>(self, kCountAt) = At<unsigned>(self, kCountAt) + 1u;
        void* const object =
            ::nfs::CodeAt<MakeFn>(kMakeImage)(reinterpret_cast<const char*>(NFS_AT(rdata_008A2F24)));
        addField(object, NameAt(NFS_LOCATION_ADDRESS(kFrameName)), 1u);
        staging[0] = 0u;
        SeedField(object, NameAt(NFS_LOCATION_ADDRESS(kFrameName)), &staging[0]);
        At<unsigned>(object, kKindAt) = 0xau;
        Splice(self, object);
    }

    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2F14), 0xbu);  // "Simple Image"
    AddPlain(self, kMakeMulti, NFS_AT(rdata_008A2F08), 0xcu);  // "MultiImage"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2F00), 0x2u);  // "String"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2EF8), 0x3u);  // "Model"
    AddPlain(self, kMakePlain, NFS_AT(movieFieldToken), 0x7u);  // "Movie"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2EE8), 0x8u);  // "Effect"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2EE0), 0x4u);  // "List"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2ED8), 0x5u);  // "Group"
    AddPlain(self, kMakePlain, NFS_AT(rdata_008A2ECC), 0x6u);  // "Code List"

    At<unsigned>(self, kCountAt) = At<unsigned>(self, kCountAt) + 1u;
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf940, nfs::frontend::RegisterWidgetKinds_5bf940);
NFS_DIAGNOSTIC_CODE(0x005bf940, nfs::frontend::RegisterWidgetKinds_5bf940);
