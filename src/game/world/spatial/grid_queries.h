#pragma once

namespace nfs::world {
// The first 32 bytes of a grid contain scalar origins, scale and dimensions.
void GridRowColumn(const void* grid, const float* point, int* row, int* column);
unsigned GridCellContains(const int* corner, const float* point, int level);
} // namespace nfs::world
