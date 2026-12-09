#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddEntry_5b9110(void* self, const char* name, unsigned kind);
void* NFS_STDCALL MakeRectObject_5bf620(void* name);
}  // namespace nfs::frontend
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}

// A field record, the same one 0x005BF360 builds: the next field at +0x04, the
// name at +0x0C, how many bytes the value takes at +0x18, and the block that
// holds it at +0x20. The list head sits at +0x1C of the object.
constexpr unsigned kNextAt = 0x4u;
constexpr unsigned kNameAt = 0xcu;
constexpr unsigned kSizeAt = 0x18u;
constexpr unsigned kDataAt = 0x20u;
constexpr unsigned kHeadAt = 0x1cu;

constexpr unsigned kOne = 0x3f800000u;  // 1.0f

// The three names. The first two carry a %d and are formatted once per pass.
constexpr auto kTopLeftFormat = NFS_DATA_LOCATION(rdata_008A2EB8);      // "Tex %d: Top Left"
constexpr auto kBottomRightFormat = NFS_DATA_LOCATION(rdata_008A2EA0);  // "Tex %d: Bottom Right"
constexpr auto kPivotRotFormat = NFS_DATA_LOCATION(rdata_008A2E90);     // "Pivot Rot (Z)"

// The frame the original formats its names into. Thirty-two bytes, and the
// longest name it ever writes -- "Tex 3: Bottom Right" -- is twenty with its
// terminator, so the original never checks and neither does this.
constexpr unsigned kTextSize = 32u;

}  // namespace

// 0x00652AD0 and 0x00652B10 -- five-byte jumps into the allocator. Cdecl.

// 0x004647C0 -- bSPrintf. Cdecl, variadic, bare `ret`.
using SPrintfFn = int(char* out, const char* format, ...);

// 0x00460DD0 -- bStrICmp. Cdecl, bare `ret`, zero when the two match.
using StrICmpFn = int(const char* left, const char* right);

// 0x005B9110 -- register one named field. This in ecx, the name and its number
// on the stack, `ret 0x8`.
using AddFieldFn = void NFS_THISCALL(void* self, const char* name,
                                     unsigned kind);

// 0x005BF620 -- make the object this one then extends. Stdcall, `ret 0x4`,
// answers the object.
using MakeObjectFn = void* NFS_STDCALL(void* name);

namespace {

// Register one field under a name that has already been formatted, walk the
// list for it, and put the default in.
//
// The walk is the original's: from the head, comparing the name of each record
// against the buffer, stopping at the first match or at the end. Nothing
// guards the pointer afterwards -- if the list ran out, the original reads
// through null. The field was just registered, so that does not happen, but
// the barrier is there because the compiler has no way of knowing it.
void FillNamedField(void* object, const char* name, unsigned kind,
                    const unsigned* value) {
    ::nfs::Named<AddFieldFn>(&::nfs::frontend::AddEntry_5b9110)(object, name, kind);

    unsigned char* field = At<unsigned char*>(object, kHeadAt);
    while (field != nullptr) {
        if (::nfs::Named<StrICmpFn>(&::nfs::str::CompareNoCase)(At<const char*>(field, kNameAt),
                                                  name) == 0) {
            break;
        }
        field = At<unsigned char*>(field, kNextAt);
    }
    __asm__("" : "+r"(field));

    ::nfs::memory::runtime::Release(At<void*>(field, kDataAt));
    const unsigned size = At<unsigned>(field, kSizeAt);
    At<void*>(field, kDataAt) = nullptr;
    if (size != 0u) {
        void* const block = memory::runtime::Allocate(size);
        At<void*>(field, kDataAt) = block;
        CopyForward(block, value, size);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005BF710 -- make the object 0x005BF620 makes and give it the seven fields
// that belong to this kind of it: three texture corners at the top left, three
// at the bottom right, and one pivot rotation.
//
// The seven defaults come out of one frame of seven words, overlapping the way
// the original overlaps them:
//
//     0, 0,           -- "Tex %d: Top Left", read from here
//     1.0f, 1.0f,     -- "Tex %d: Bottom Right", read from here
//     0, 0, 0         -- "Pivot Rot (Z)", read from here
//
// so the top-left run reads the two zeros and then on into the ones, and the
// bottom-right run reads the two ones and then on into the trailing zeros.
// Which of those a field actually sees is decided by its own recorded size at
// +0x18, which this code does not know and the original does not check. The
// frame is one array for that reason.
//
// The two numbered fields are registered three times each, for 1, 2 and 3.
// The pivot rotation is formatted through the same printf with no argument at
// all -- its name has no %d -- which is what the original does.
//
// stdcall, one argument, `ret 0x4`. Answers the object; 0x005BF940 reads it.
// ---------------------------------------------------------------------------

void* NFS_STDCALL MakeTexturedObject_5bf710(void* name) {
    void* const object = ::nfs::Named<MakeObjectFn>(&::nfs::frontend::MakeRectObject_5bf620)(name);

    unsigned frame[7];
    frame[0] = 0u;
    frame[1] = 0u;
    frame[2] = kOne;
    frame[3] = kOne;
    frame[4] = 0u;
    frame[5] = 0u;
    frame[6] = 0u;

    char text[kTextSize];
    SPrintfFn* const format = ::nfs::Named<SPrintfFn>(&::nfs::str::Format);

    for (int index = 1; index <= 3; ++index) {
        format(text, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTopLeftFormat)), index);
        FillNamedField(object, text, 3u, &frame[0]);
    }

    for (int index = 1; index <= 3; ++index) {
        format(text, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kBottomRightFormat)), index);
        FillNamedField(object, text, 3u, &frame[2]);
    }

    format(text, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kPivotRotFormat)));
    FillNamedField(object, text, 4u, &frame[4]);

    return object;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf710, nfs::frontend::MakeTexturedObject_5bf710);
NFS_DIAGNOSTIC_CODE(0x005bf710, nfs::frontend::MakeTexturedObject_5bf710);
