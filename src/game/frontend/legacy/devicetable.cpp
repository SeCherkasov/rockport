#include "core/hook.h"
#include "core/original.h"

// The two halves of one lookup: entry N of the device container.
//
// 0x008370C0 is cdecl and two words wide -- container and index. All it does
// is swap the container for the container's own +0x08 and tail-jump to
// 0x00848510, which is where the table actually lives. Because the jump is a
// tail jump, 0x00848510 sees the same two words and answers into the same eax;
// from the caller's side the pair is one function with one `ret`.
//
// 0x00848510 has no call site of its own -- the jump is the only way in --
// so the analysis found it by padding, not by a seed. The table is 0x14
// records of 0x27 bytes at +0x9D0 of the object, each holding a name; an
// empty first byte means the slot is unused, and an unused slot answers null
// exactly as an out-of-range index does. The bound is compared **signed**
// (`cmp ecx,0x14; jge`), so a negative index walks below the table rather than
// being refused; that is the original's arithmetic and it is kept.
//
// Both live in `frontend` because that is what the callers say: all five
// callers of 0x008370C0 -- 0x00514300 and 0x00514320 (movie.cpp), 0x0053E2F0,
// 0x00540770 (deviceoptionrows.cpp) and 0x005409A0 (devicenamerows.cpp) --
// build the controller rows of the options screen. Their own distance in the
// image says nothing and was not used.

namespace nfs::frontend {
namespace {

constexpr unsigned kRecords = 0x14u;
constexpr unsigned kRecordSize = 0x27u;
constexpr unsigned kTableAt = 0x9d0u;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00848510. The record itself, or null when the index is past the end or the
// slot is empty. eax is cleared before the bound is tested, which is why both
// refusals answer the same way.
char* NameSlot_848510(void* base, int index) {
    if (index >= static_cast<int>(kRecords)) {
        return nullptr;
    }
    char* const slot = static_cast<char*>(base) + kTableAt +
                       static_cast<unsigned>(index) * kRecordSize;
    if (*slot == '\0') {
        return nullptr;
    }
    return slot;
}

// 0x008370C0. Entry N of the container behind the caller's handle.
char* EntryOfContainer_8370c0(void* container, int index) {
    return NameSlot_848510(At<void*>(container, 0x8), index);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00848510, nfs::frontend::NameSlot_848510);
NFS_DIAGNOSTIC_CODE(0x00848510, nfs::frontend::NameSlot_848510);
NFS_BIND_CODE(0x008370c0, nfs::frontend::EntryOfContainer_8370c0);
NFS_DIAGNOSTIC_CODE(0x008370c0, nfs::frontend::EntryOfContainer_8370c0);
