#include "game/audio/vehicle/bottomout_sequence_counters.h"
namespace nfs::audio {
namespace {std::array<int,3> counters{};}
std::array<int,3>& BottomOutSequenceCounters(){return counters;}
}
