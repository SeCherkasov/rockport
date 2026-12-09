#pragma once

#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/pursuit_formation_interfaces.h"
#include "game/ai/pursuit/formation_computation.h"

namespace nfs::ai {

// One selection owns only a temporary vector of borrowed candidate pointers.
// The definition, sources, sink and original incoming cells remain borrowed.
class FormationSpotSelection {
public:
    static void Execute(AIPursuit&, volatile unsigned* arguments);

private:
    struct SharedCells {
        volatile unsigned valueOrTotal;
        volatile unsigned allocatorOrPriority;
    };
    static_assert(sizeof(SharedCells) == 8);
    FormationSpotSelection(AIPursuit&, volatile unsigned*);
    static void Run(void*);
    static void Release(void*);
    void GatherCandidates();
    void SelectSpots();
    bool HasRoom() const;
    unsigned ChooseCandidate();
    void AppendCandidate(unsigned cursor);

    AIPursuit& pursuit_;
    volatile unsigned* arguments_;
    formation::ScratchVector candidates_;
    SharedCells cells_;
    const formation::ScratchVector* sources_;
    volatile bool armed_;
};
}  // namespace nfs::ai
