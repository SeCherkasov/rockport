#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_roadblockflow.h"
#include "core/original_data/shared/objects.h"

// Speech_RoadblockFlow_NailedSomethingInRB, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00700b50 / 0x00700b90: OR flags into +0x24, the second sharing the same
// argument slot as the first without reading it.
void NFS_THISCALL Speech_RoadblockFlow_NailedSomethingInRB(void* self, unsigned extra) {
    auto* const roadblockflow = static_cast<::nfs::audio::Speech_RoadblockFlow*>(self);
    unsigned flags = roadblockflow->field_24;
    if ((flags & 0x40000u) == 0 && (flags & 0x88u) == 0) {
        roadblockflow->field_14 = *reinterpret_cast<unsigned*>(NFS_AT_INT(publishedWorldClockTicks));
        roadblockflow->field_24 |= 0x40000u;
    }
    roadblockflow->field_24 |= (extra | 0x80u);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00700b50, nfs::sweep03::Speech_RoadblockFlow_NailedSomethingInRB);
NFS_DIAGNOSTIC_CODE(0x00700b50, nfs::sweep03::Speech_RoadblockFlow_NailedSomethingInRB);
