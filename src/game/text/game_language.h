#pragma once

namespace nfs::text {

// The runtime selection is a full word, not a bounded language enum.
// Its address also marks the end of the separate language descriptor table.
class GameLanguage {
public:
    static constexpr unsigned kUnselected = 0xffffffffu;

    // Each request observes the current word, including callback changes.
    static unsigned Current() __attribute__((noipa));

    // SetCurrentLanguage publishes here after releasing the old resources and
    // before synchronizing/loading the new selection. No validation is added.
    static void PublishSelection(unsigned selection) __attribute__((noipa));
};

}  // namespace nfs::text
