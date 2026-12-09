#pragma once

namespace nfs::world {

class TimeOfDay final {
public:
    static unsigned Current();
    static void Advance();
};

}  // namespace nfs::world
