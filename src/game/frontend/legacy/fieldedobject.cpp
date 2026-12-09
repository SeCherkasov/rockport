#include "core/original_data/shared/text_tokens.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddEntry_5b9110(void* self, const char* name, unsigned kind);
}  // namespace nfs::frontend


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

// The object this makes is forty bytes. Two vtables -- one at +0x00, one at
// +0x14 -- two words of allocator poison, and the head of the field list at
// +0x1C, which the five registrations below fill in.
constexpr unsigned kObjectSize = 0x28u;
constexpr auto kFirstVtable = NFS_DATA_LOCATION(rdata_008A2DEC, 0x28);
constexpr auto kSecondVtable = NFS_DATA_LOCATION(rdata_008A2C14, 0x4);
constexpr unsigned kPoison = 0xabadcafeu;
constexpr unsigned kHeadAt = 0x1cu;

// A field record: the next one at +0x04, how many bytes its value takes at
// +0x18, and the block holding that value at +0x20.
constexpr unsigned kNextAt = 0x4u;
constexpr unsigned kSizeAt = 0x18u;
constexpr unsigned kDataAt = 0x20u;

// The five names, and the number each is registered under.
constexpr auto kColourName = NFS_DATA_LOCATION(rdata_008A2E70);    // "Color"
constexpr auto kPivotName = NFS_DATA_LOCATION(rdata_008A2E68);     // "Pivot"
constexpr auto kPositionName = NFS_DATA_LOCATION(positionFieldToken);  // "Position"
constexpr auto kRotationName = NFS_DATA_LOCATION(rdata_008A2E5C);  // "Rotation"
constexpr auto kSizeName = NFS_DATA_LOCATION(rdata_008A2E54);      // "Size"

constexpr unsigned kOne = 0x3f800000u;  // 1.0f
constexpr unsigned kFull = 0xffu;

}  // namespace

// 0x00652AC0, 0x00652AD0, 0x00652B10 -- five-byte jumps into the allocator.
// Cdecl. The first is the one the object itself comes out of; the second and
// third are the pair the field blocks are taken from and given back to.

// 0x005B59C0 -- hand the fresh object whatever the caller passed in. This in
// ecx, one argument, `ret 0x4`.
using AdoptFn = void NFS_THISCALL(void* self, void* name);

// 0x005B9110 -- register one named field. This in ecx, the name and its number
// on the stack, `ret 0x8`.
using AddFieldFn = void NFS_THISCALL(void* self, const char* name,
                                     unsigned kind);

// ---------------------------------------------------------------------------
// 0x005BF360 -- make one of these objects, give it the five fields every one
// of them has, and put the default value into each.
//
// The five fields are registered in the order Color, Pivot, Position,
// Rotation, Size, and the list at +0x1C comes back in that same order: the
// walk below visits them in the order they went in.
//
// The defaults live in one frame of fourteen words, which the original writes
// out before it starts walking and then reads five overlapping runs out of.
// Laid out from the low end, the frame is
//
//     0, 0, 0,              -- Pivot, and Position after it: the same three
//                              words serve both, read twice
//     1.0f, 1.0f, 1.0f,     -- Size
//     255, 255, 255, 255,   -- Color, four whole words rather than four bytes
//     0, 0, 0, 1.0f         -- Rotation, an identity quaternion
//
// and it is kept here as one array for that reason: a field whose recorded
// size is larger than its run reads on into the next one, which is what the
// original does, and splitting the frame into five separate locals would send
// that read somewhere else entirely.
//
// Each step frees whatever block the field held, clears the pointer, and --
// only if the field's size at +0x18 is not zero -- takes a new block and
// copies the default in. A field of size zero is left holding null.
//
// The allocation of the object itself is checked, but everything after it is
// not: a failed allocation leaves a null in ebx and the original goes on to
// call through it and then read its list head. That is transcribed as it
// stands, with a barrier so the compiler cannot conclude the pointer is good.
//
// stdcall, one argument, `ret 0x4`. Answers the object; 0x005BF620 reads it.
// ---------------------------------------------------------------------------

void* NFS_STDCALL MakeFieldedObject_5bf360(void* name) {
    unsigned char* object =
        static_cast<unsigned char*>(::nfs::memory::runtime::Allocate(kObjectSize));
    if (object != nullptr) {
        At<unsigned>(object, 0x04) = kPoison;
        At<unsigned>(object, 0x08) = kPoison;
        At<unsigned>(object, 0x0c) = 0u;
        At<unsigned>(object, 0x10) = 0u;
        At<unsigned>(object, 0x00) = NFS_LOCATION_ADDRESS(kFirstVtable);
        At<unsigned>(object, 0x14) = NFS_LOCATION_ADDRESS(kSecondVtable);
        // The head of the field list: written here as a word and read back
        // below as `unsigned char*`, which is two types at one address.
        ::nfs::StoreWord(object, kHeadAt, 0u);
        At<unsigned>(object, 0x20) = 0u;
        At<unsigned>(object, 0x18) = 0u;
    }
    __asm__("" : "+r"(object));

    ::nfs::CodeAt<AdoptFn>(0x005b59c0u)(object, name);

    AddFieldFn* const addField = ::nfs::Named<AddFieldFn>(&::nfs::frontend::AddEntry_5b9110);
    addField(object, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kColourName)), 6u);
    addField(object, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kPivotName)), 4u);
    addField(object, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kPositionName)), 4u);
    addField(object, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kRotationName)), 5u);
    addField(object, reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kSizeName)), 4u);

    unsigned frame[14];
    frame[0] = 0u;
    frame[1] = 0u;
    frame[2] = 0u;
    frame[3] = kOne;
    frame[4] = kOne;
    frame[5] = kOne;
    frame[6] = kFull;
    frame[7] = kFull;
    frame[8] = kFull;
    frame[9] = kFull;
    frame[10] = 0u;
    frame[11] = 0u;
    frame[12] = 0u;
    frame[13] = kOne;

    // Where each field's default starts in that frame: Color at the run of
    // 255s, Pivot and Position both at the leading zeros, Rotation at the
    // trailing quaternion, Size at the ones.
    const unsigned* const defaults[5] = {&frame[6], &frame[0], &frame[0],
                                         &frame[10], &frame[3]};

    unsigned char* field = At<unsigned char*>(object, kHeadAt);
    for (unsigned step = 0; step < 5u; ++step) {
        ::nfs::memory::runtime::Release(At<void*>(field, kDataAt));
        const unsigned size = At<unsigned>(field, kSizeAt);
        At<void*>(field, kDataAt) = nullptr;
        if (size != 0u) {
            void* const block = ::nfs::memory::runtime::Allocate(size);
            At<void*>(field, kDataAt) = block;
            CopyForward(block, defaults[step], size);
        }
        if (step != 4u) {
            field = At<unsigned char*>(field, kNextAt);
        }
    }

    return object;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf360, nfs::frontend::MakeFieldedObject_5bf360);
NFS_DIAGNOSTIC_CODE(0x005bf360, nfs::frontend::MakeFieldedObject_5bf360);
