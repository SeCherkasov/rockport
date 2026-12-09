#pragma once

namespace nfs::net {

// Writes a named value, adding quotes for blanks/commas and percent escapes
// according to the current character table. Storage is borrowed and may alias.
// A null value removes the field. Returns the final text length, or -1.
int PutEscapedParameter(char* text, int capacity, const char* name,
                        const char* value);

}  // namespace nfs::net
