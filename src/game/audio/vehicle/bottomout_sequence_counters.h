#pragma once
#include <array>
namespace nfs::audio {
// Three original BSS counters00914AE0/E4/E8. Audio-object/race teardown does
// not reset their sequence; all BottomOut owners borrow the same storage.
std::array<int,3>& BottomOutSequenceCounters();
}
