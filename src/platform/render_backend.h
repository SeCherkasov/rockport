#pragma once

namespace nfs::platform::render {

// Validate the configured native Vulkan/OpenGL backend before game initialization.
bool InitializeBackend();
const char* BackendName();

}  // namespace nfs::platform::render
