#pragma once

namespace nfs::race {

// Preserve the tested state word as the result; no meaning for its bits is assumed.
unsigned RaiseStartupFlagIfClear();

}  // namespace nfs::race
