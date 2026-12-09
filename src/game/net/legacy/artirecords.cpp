#include "game/containers/packed_group_relocation.h"
#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::message {
unsigned ResolveTree_5d7ad0(void* node, void* container);;
using ResolveTree_5d7ad0Fn = unsigned(void* node, void* container);;
}  // namespace nfs::message

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL CountFirst_5cec10(void* self, unsigned key);
void* NFS_THISCALL FindFirst_5cec70(void* self, unsigned key, unsigned index, unsigned bound);
void* NFS_THISCALL Resolve_5c8140(void* self);
}  // namespace nfs::attrib
namespace nfs::world {
}  // namespace nfs::world



// Band F: 0x00789BE0 -- build the record set this object stands on and walk
// its 'Arti' entries once.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The two twelve-byte blocks the original lays out in its 0x18 bytes of frame.
// Each is one word taken out of the object and two zeroes; nothing else in the
// frame is ever written.
struct Block {
    void* value;
    unsigned second;
    unsigned third;
};

// 0x005D20F0 -- cdecl, four stack words. PackedGroupRelocation::Apply
// lays the four words out again as a block of its own, calls 0x005CF5F0 on the
// object the third word points at, and answers that object -- so the answer
// here is the first word of the block built from +0x18.

// 0x005D7AD0 and 0x00789650 -- cdecl, two stack words each, both with a bare
// `ret`. The three calls together are cleaned by the one
// `add esp,0x20` at 0x00789C2B: four words and two and two.
using PrepareFn = unsigned (void* set, void* spare);
using RegisterFn = void(void* set, void* spare);

// 0x005CEC10 -- thiscall, one stack word. Ours:
// nfs::attrib::CountFirst_5cec10.
using CountFn = unsigned NFS_THISCALL(void* self, unsigned key);

// 0x005CEC70 -- thiscall, three stack words. Ours:
// nfs::attrib::FindFirst_5cec70. It answers the end of the range when it
// misses, which is why the count above is what bounds the walk and not the
// pointer.
using FindFn = void* NFS_THISCALL(void* self, unsigned key, unsigned index,
                                  unsigned bound);

// 0x005CF0D0 -- thiscall, one stack word, `ret 0x4`. Ours:
// UGroup::LocateSecond.
using TouchFn = void* NFS_THISCALL(void* record, unsigned key);

// 0x005C8140 -- thiscall, no stack word. Ours: nfs::attrib::Resolve_5c8140.
using ResolveFn = void* NFS_THISCALL(void* record);

// Both keys are four-character codes written as words: 0x41727469 spells
// "Arti" and 0x53426172 spells "SBar" when read most significant byte first,
// which is how the game writes this family of keys.
constexpr unsigned kArti = 0x41727469u;
constexpr unsigned kSBar = 0x53426172u;

constexpr unsigned kFirstWord = 0x18u;
constexpr unsigned kSecondWord = 0x1cu;
constexpr unsigned kSet = 0x14u;

constexpr unsigned kRecordBytes = 0x10u;

}  // namespace

// ---------------------------------------------------------------------------
// 0x00789BE0 -- thiscall, no stack word, bare `ret` at 0x00789C8A. The object
// comes in ecx and is held in edi. The answer is `xor eax,eax` then
// `setne al` over +0x14 against zero, so it is a clean one-or-nought and this
// is declared unsigned to retain the full DWORD reply.
//
// The two blocks are handed to 0x005D20F0 in the order the pushes give them:
// the deepest push is the last argument, so it is (1, &second, &first, 0), and
// the answer comes back out of the first block.
//
// Everything after the answer is stored reads the object again rather than the
// register -- `mov ecx,DWORD PTR [edi+0x14]` at 0x00789C3D -- and that is kept
// here, because 0x005D7AD0 and 0x00789650 both ran before the store and either
// could have put something else there.
//
// The walk is bounded by the count and not by the pointer: 0x005CEC70 answers
// the end of the range when it misses, and the original compares the count
// UNSIGNED against zero (`jbe 0x00789C79`). Both calls in the body of the walk
// answer something and the original keeps neither; they are made for what they
// do to the record, and the record cursor steps sixteen bytes a turn.
unsigned NFS_THISCALL BuildArtiRecords_789be0(void* self) {
    Block first = {At<void*>(self, kFirstWord), 0u, 0u};
    Block second = {At<void*>(self, kSecondWord), 0u, 0u};

    void* const set = ::nfs::containers::PackedGroupRelocation::Apply(
        1u, &second, reinterpret_cast<void**>(&first), 0u);

    ::nfs::Named<::nfs::message::ResolveTree_5d7ad0Fn>(&::nfs::message::ResolveTree_5d7ad0)(set, nullptr);
    ::nfs::CodeAt<RegisterFn>(0x00789650u)(set, nullptr);

    At<void*>(self, kSet) = set;

    const unsigned count = ::nfs::Named<CountFn>(&::nfs::attrib::CountFirst_5cec10)(set, kArti);
    unsigned char* record =
        static_cast<unsigned char*>(::nfs::Named<FindFn>(&::nfs::attrib::FindFirst_5cec70)(
            At<void*>(self, kSet), kArti, 0xffffffffu, 0xffffffffu));

    for (unsigned left = count; left != 0u; --left) {
        reinterpret_cast<::nfs::attrib::UGroup*>(record)->LocateSecond(kSBar);
        ::nfs::Named<ResolveFn>(&::nfs::attrib::Resolve_5c8140)(record);
        record += kRecordBytes;
    }

    return At<void*>(self, kSet) != nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00789be0, nfs::net::BuildArtiRecords_789be0);
NFS_DIAGNOSTIC_CODE(0x00789be0, nfs::net::BuildArtiRecords_789be0);
