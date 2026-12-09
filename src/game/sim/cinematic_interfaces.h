#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::sim {
struct CinematicInterfaceEntries;

// INIS and EventSequencer::IContext are registry links, not whole activities.
struct __attribute__((may_alias)) CinematicInterface : RegisteredInterface {
    static unsigned Key();
    static CinematicInterface* Initialize(void* storage, void* registry);
    void* Release();
    CinematicInterface* Delete(unsigned flags);

private:
    friend struct CinematicInterfaceEntries;
    CinematicInterface* DeleteArgument(const volatile unsigned& flags);
};
struct __attribute__((may_alias)) SequencerContextInterface : RegisteredInterface {
    static unsigned Key();
    static SequencerContextInterface* Initialize(void* storage, void* registry);
    void* Release();
    SequencerContextInterface* Delete(unsigned flags);

private:
    friend struct CinematicInterfaceEntries;
    SequencerContextInterface* DeleteArgument(const volatile unsigned& flags);
};
static_assert(sizeof(CinematicInterface) == 8);
static_assert(sizeof(SequencerContextInterface) == 8);
}  // namespace nfs::sim
