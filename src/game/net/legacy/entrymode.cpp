#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// 0x00735C10 -- set the mode word on one entry of the table and clear it on
// the four the object names beside it.
//
// thiscall, two stack arguments, `ret 8`. The first picks the entry out of the
// array that starts at +0x08 of the object; the second is a flag, read as a
// byte. An empty slot is the whole refusal: nothing else happens.
//
// The deadline at +0x125C is the same figure every time -- the counter at
// 0x00925AE8 through two scale constants and an offset -- and it is written
// before anything is decided. The arithmetic stays on the coprocessor stack
// from the `fild` to the truncation, with no store in between, so there is
// nothing to round here and no narrowing to reproduce.
//
// The mode itself is 4 or 6, chosen by the flag: `setne` on the byte, then
// `eax*2 + 4`. Writing it is skipped when it is already there. The original
// follows the write with `cmp eax,2` and, when that holds, seeds three more
// fields -- but eax is 4 or 6 by construction and the branch is never taken.
// It is written out here as the original wrote it; GCC folds it away, which is
// the same thing the processor does with it.
//
// When the object's own state word is 2 the mode is cleared instead, and the
// four siblings are not touched at all -- the clearing path joins the common
// tail at 0x00735C9D, which is guarded on the byte at +0x1154 of the entry.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x007C4B80 -- the runtime's _ftol; nothing on the stack, answer in edx:eax.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

// One sibling: cleared only when it exists, is not the entry just written, and
// is not already clear.
void ClearSibling(void* other, void* entry) {
    if (other == nullptr || other == entry) {
        return;
    }
    if (static_cast<::nfs::frontend::OnlineRacer*>(other)->field_1144 == 0) {
        return;
    }
    static_cast<::nfs::frontend::OnlineRacer*>(other)->field_1144 = 0;
}

}  // namespace

void NFS_THISCALL SetEntryMode_735c10(void* self, int index, unsigned char on) {
    // The online manager has four racer slots at +0x08; the index arrives
    // from the packet reader as an unrestricted DWORD.
    if (static_cast<unsigned>(index) >= 4u) {
        return;
    }
    auto* const obj = static_cast<OnlineManager*>(self);
    void* const entry = ::nfs::race::RacerSlotAtIndex(self, static_cast<unsigned>(index));
    if (entry == nullptr) {
        return;
    }

    long double deadline = static_cast<long double>(NFS_OBJ(publishedWorldClockTicks));
    deadline *= Constant(NFS_AT(sharedQuarterMillisecond));
    deadline *= Constant(NFS_AT(sharedFloat4000));
    deadline += Constant(NFS_AT(sharedGeneralHalf));
    static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_125c =
        TruncateToInt(deadline);
    __asm__ volatile("" ::: "memory");

    if (obj->field_0 == 2) {
        if (static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1144 != 0) {
            static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1144 = 0;
        }
    } else {
        const int chosen = (on != 0 ? 1 : 0) * 2 + 4;
        if (chosen != static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1144) {
            static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1144 = chosen;
            if (chosen == 2) {
                // Unreachable: chosen is 4 or 6. See the note above.
                auto* const racer = static_cast<::nfs::frontend::OnlineRacer*>(entry);
                racer->field_1258 = 0x13880u;
                racer->field_1254 = 0x5dc0u;
                static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1260 = 0;
            }
        }
    }

    if (At<unsigned char>(entry, 0x1154) == 0) {
        return;
    }

    __asm__ volatile("" ::: "memory");
    ClearSibling(obj->field_8, entry);
    __asm__ volatile("" ::: "memory");
    ClearSibling(obj->field_c, entry);
    __asm__ volatile("" ::: "memory");
    ClearSibling(obj->field_10, entry);
    __asm__ volatile("" ::: "memory");
    ClearSibling(obj->field_14, entry);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00735c10, nfs::net::SetEntryMode_735c10);
NFS_DIAGNOSTIC_CODE(0x00735c10, nfs::net::SetEntryMode_735c10);
