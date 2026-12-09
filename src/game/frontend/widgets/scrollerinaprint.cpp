#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep22 {
void NFS_THISCALL MarkSubtrees_586830(void* self);
void NFS_THISCALL ScrollerSlot_Show(void* self);
}  // namespace nfs::sweep22



// Scrollerina_Print, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The original's iterators are held one word past the node they name, so every
// comparison and every step goes through this. A null stays null.
inline unsigned char* Back(unsigned char* cursor) {
    return cursor != nullptr ? cursor - 4 : nullptr;
}

}  // namespace

// 0x00586A10. thiscall with no stack arguments; slot 3 of the table at
// 0x0089D344.
//
// It walks the object's own list, which begins at +8 and ends at +4, and for
// each of its entries either splices it through 0x00586830 -- when the second
// list at +0x28 is spent -- or matches it against that second list entry by
// entry.
//
// A match hands each pair either to 0x00515C00, when the second entry carries
// something at +0x8C, or to 0x00515D70 with the text at 0x008941F8. The pass
// ends when either walk reaches its own end, and it is *both* ends together
// that stop it: reaching the second list's end alone is not enough while the
// first still has entries.
//
// Every cursor here names the node one word further on, which is why each
// comparison steps back by four. The original also asks whether the address
// `self + 8` is null before stepping back from it; that can never be, and it is
// left out.
void NFS_THISCALL Scrollerina_Print(void* self) {
    unsigned char* const object = static_cast<unsigned char*>(self);
    unsigned char* const own_end = object + 4;
    unsigned char* const other_end = object + 0xc;

    unsigned char* other = Read<unsigned char*>(object, 0x28);
    unsigned char* entry = Back(Read<unsigned char*>(object, 8));

    using Step = void NFS_THISCALL(void*);
    using SetText = void(void*, void*);
    using SetFormatted = int (void*, const void*, void*);

    for (;;) {
        if (entry == own_end) {
            return;
        }

        if (other != nullptr && other != other_end) {
            unsigned char* const held = entry;
            unsigned char* const other_held = other;

            unsigned char* mate = Back(Read<unsigned char*>(other, 0xc));
            other += 0xc;

            ::nfs::Named<Step>(&::nfs::sweep22::ScrollerSlot_Show)(entry);

            unsigned char* next = Read<unsigned char*>(entry, 0xc);
            entry += 0xc;

            for (;;) {
                unsigned char* const item = Back(next);
                if (item == Back(entry)) {
                    break;
                }

                void* const label = Read<void*>(mate, 0x8c);
                if (label != nullptr) {
                    ::nfs::CodeAt<SetText>(0x00515c00u)(Read<void*>(item, 0xc),
                                                        label);
                } else {
                    ::nfs::frontend::FEString::Format(
                        Read<void*>(item, 0xc),
                        reinterpret_cast<const void*>(NFS_AT(singleStringFormat)), mate + 0xc);
                }

                mate = Back(Read<unsigned char*>(mate, 4));
                if (mate == Back(other) &&
                    Back(Read<unsigned char*>(item, 4)) == Back(entry)) {
                    break;
                }
                next = Read<unsigned char*>(item, 4);
            }

            entry = held;
            other = Back(Read<unsigned char*>(other_held, 4));
        } else {
            ::nfs::Named<Step>(&::nfs::sweep22::MarkSubtrees_586830)(entry);
        }

        entry = Back(Read<unsigned char*>(entry, 4));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00586a10, nfs::frontend::Scrollerina_Print);
NFS_DIAGNOSTIC_CODE(0x00586a10, nfs::frontend::Scrollerina_Print);
