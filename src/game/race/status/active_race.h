#pragma once

namespace nfs::race {
struct RaceParameters;

const RaceParameters* ActiveRaceParameters();
unsigned IsDragRaceActive();
unsigned IsTollboothRaceActive();
}
