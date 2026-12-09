#pragma once

#include "game/ai/pursuit/pursuit_formation_interfaces.h"

namespace nfs::ai {

// One assignment owns the distance matrix and the remaining maximum per cop.
// The three input vectors, their elements, and all four formal cells are borrowed.
class FormationAssignment {
public:
    static void NFS_STDCALL Assign(const formation::ScratchVector* places,
        const formation::ScratchVector* cops, const formation::ScratchVector* spots,
        int mode) __attribute__((naked, noipa));

private:
    // Native reuses the first physical formal as the current row's F32 scratch.
    struct BorrowedArguments {
        unsigned volatile placesOrRow;
        unsigned volatile cops;
        unsigned volatile spots;
        int volatile mode;
    };
    static_assert(sizeof(BorrowedArguments) == 16);
    static_assert(offsetof(BorrowedArguments, mode) == 12);
    explicit FormationAssignment(BorrowedArguments* arguments);
    static void Execute(volatile unsigned* arguments) __attribute__((noipa));
    static void Run(void*);
    static void Release(void*);
    void BuildDistances();
    void AssignRemainingSpots();
    int FindFarthestRow(unsigned& maximum);
    int FindMaximumColumn(int row, unsigned maximum) const;
    int FindNearestCop(int column) const;
    void ApplySpot(int cop, int column);
    void CloseAssignment(int cop, int column);
    void AppendDistance(unsigned& first, unsigned& last);
    void AppendMaximum();

    BorrowedArguments* arguments_;
    const formation::ScratchVector* spotsForRounds_;
    int copCount_, spotCount_;
    formation::ScratchVector distances_, maxima_;
    // These cells are passed by address to the existing vector specializations.
    volatile unsigned distance_, farthest_;
    volatile unsigned distanceAllocator_, maximumAllocator_;
    volatile int cleanupCredit_;
};
}  // namespace nfs::ai
