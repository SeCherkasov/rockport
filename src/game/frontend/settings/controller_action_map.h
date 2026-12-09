#pragma once

namespace nfs::frontend {

enum class ControllerActionContext { Frontend, Driving };

// The action queue uses this hash to select the corresponding input map.
unsigned ControllerActionMapHash(ControllerActionContext context,
                                 unsigned profileIndex, bool alternate);

}  // namespace nfs::frontend
