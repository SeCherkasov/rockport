#pragma once

namespace nfs::net {

// Removes the existing named entry and reserves its replacement at the end.
// Returns the value's insertion point, or null after any earlier mutations.
// A null name first clears the buffer and reserves an unnamed value. The name
// and text are borrowed and may overlap; no name snapshot is made.
char* ReserveParameterSlot(char* text, int capacity, const char* name,
                            int valueLength)
    __attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")));

}  // namespace nfs::net
