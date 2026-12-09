#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/active_race.h"
#include "game/race/status/race_status.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
const RaceParameters* ActiveRaceParameters() {
    const auto* const status =
        *reinterpret_cast<const volatile RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    return status != nullptr ? static_cast<const RaceParameters*>(status->parameters) : nullptr;
}

unsigned IsDragRaceActive() {
    constexpr int kDragRaceType = 2;
    const auto* const parameters = ActiveRaceParameters();
    return parameters != nullptr && parameters->RaceType() == kDragRaceType;
}

unsigned IsTollboothRaceActive() {
    constexpr int kTollboothRaceType = 4;
    const auto* const parameters = ActiveRaceParameters();
    return parameters != nullptr && parameters->RaceType() == kTollboothRaceType;
}

// The object in the global is released through its first virtual and the
// global is cleared. Two spellings of it are in the image: in five copies
// the test jumps onto the clearing store, in two it jumps over it to the
// return. Both leave the global zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
void ReleasePublishedRaceStatus() {
    void* held = *reinterpret_cast<void**>(::nfs::race::PublishedRaceStatus::Address());
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    *reinterpret_cast<unsigned*>(::nfs::race::PublishedRaceStatus::Address()) = 0u;
}

}  // namespace nfs::race

namespace nfs::shape4 {
template <unsigned Value>
unsigned StateIsExactly() {
    const auto* const parameters = race::ActiveRaceParameters();
    return parameters != nullptr && static_cast<unsigned>(parameters->RaceType()) == Value;
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x00404ac0, nfs::shape4::StateIsExactly<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00404ac0, nfs::shape4::StateIsExactly<0x8u>);
NFS_BIND_CODE(0x00404af0, nfs::shape4::StateIsExactly<0x5u>);
NFS_DIAGNOSTIC_CODE(0x00404af0, nfs::shape4::StateIsExactly<0x5u>);
NFS_BIND_CODE(0x004d6150, nfs::race::IsDragRaceActive);
NFS_DIAGNOSTIC_CODE(0x004d6150, nfs::race::IsDragRaceActive);
NFS_BIND_CODE(0x0050e1b0, nfs::race::IsTollboothRaceActive);
NFS_DIAGNOSTIC_CODE(0x0050e1b0, nfs::race::IsTollboothRaceActive);
NFS_BIND_CODE(0x005dbd50, nfs::race::ReleasePublishedRaceStatus);
NFS_DIAGNOSTIC_CODE(0x005dbd50, nfs::race::ReleasePublishedRaceStatus);

}  // namespace
