#include "core/original_data/shared/race_effect_mode_override.h"
#include "game/race/session/session_race_settings.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// SortAndRank, zWorld.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00735D20  426 bytes. Ranking up to four objects and writing each one's
// place back into it at +0x1168. The order is a bubble sort over a class
// number -- 2 for class word 0x0c, 0 for 1, 1 for anything else -- broken,
// when two share a class and neither of the two global switches is set, by an
// integer field for class 0 and a float field for the rest. The tie-break
// nudges the class number of the loser rather than answering directly, which
// is why one comparison covers both.
namespace {

int RankClass_735d20(void* item) {
    const int kind = At<int>(item, 0x1170);
    if (kind == 0x0c) {
        return 2;
    }
    return kind == 1 ? 0 : 1;
}

}  // namespace

void NFS_THISCALL SortAndRank_735d20(void* self) {
    void* items[4];
    unsigned count = 0;
    for (unsigned i = 0; i < 4; ++i) {
        void* const item = At<void*>(self, 0x08 + i * 4);
        if (item != nullptr) {
            items[count] = item;
            ++count;
        }
    }

    bool swapped;
    do {
        swapped = false;
        for (unsigned i = 0; i + 1 < count; ++i) {
            void* const a = items[i];
            void* const b = items[i + 1];
            int ka = RankClass_735d20(a);
            int kb = RankClass_735d20(b);

            if (ka == kb && ::nfs::race::SessionRaceSettings::Current().unk_41 == 0 &&
                AtGlobal<int>(NFS_AT_INT(raceEffectModeOverride)) == 0) {
                if (ka == 0) {
                    const int va = At<int>(a, 0x1174);
                    const int vb = At<int>(b, 0x1174);
                    if (va != vb) {
                        if (va < vb) {
                            ++kb;
                        } else {
                            ++ka;
                        }
                    }
                } else {
                    const float fa = At<float>(a, 0x11e4);
                    const float fb = At<float>(b, 0x11e4);
                    if (fa != fb) {
                        if (fa > fb) {
                            ++kb;
                        } else {
                            ++ka;
                        }
                    }
                }
            }

            if (ka > kb) {
                items[i] = b;
                items[i + 1] = a;
                swapped = true;
            }
        }
    } while (swapped);

    for (unsigned i = 0; i < count; ++i) {
        At<int>(items[i], 0x1168) = static_cast<int>(i) + 1;
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00735d20, nfs::sweep28::SortAndRank_735d20);
NFS_DIAGNOSTIC_CODE(0x00735d20, nfs::sweep28::SortAndRank_735d20);
