#pragma once

namespace nfs::frontend {

// Selects the legacy restricted car, event and menu catalogues.
class ContentMode final {
public:
    static unsigned Current();
    static void RestoreDefault();
};

}  // namespace nfs::frontend
