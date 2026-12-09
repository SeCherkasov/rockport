#pragma once

namespace nfs::frontend::native {

// ProcessSession has selected the installed data directory and initialized
// the native platform before entering the frontend owner.
int RunFrontend();

} // namespace nfs::frontend::native
