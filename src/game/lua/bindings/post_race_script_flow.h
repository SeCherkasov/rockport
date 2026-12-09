#pragma once

#include "core/original.h"

namespace nfs::race { struct RaceParameters; }
namespace nfs::lua {

// Script-facing completion, cancellation and presentation of the current race.
class PostRaceScriptFlow {
public:
    static int Ranking(void* racer, int fallback);
    static void Abandon();
    static void Enter();
    static void ShowSummary();

private:
    static int RankingIncoming(const volatile unsigned* arguments);
    static void DetachRacers();
    static void DetachRacer(unsigned index);
    static void PublishOutro(const race::RaceParameters* parameters);
};

} // namespace nfs::lua
