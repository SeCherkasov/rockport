#pragma once

namespace nfs::world {

// Writes left * right and returns the renderer's result pointer.
void* eMulMatrix(void* result, const void* left, const void* right);

}  // namespace nfs::world
