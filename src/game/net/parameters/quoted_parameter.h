#pragma once

namespace nfs::net {

// Writes one token, retaining blanks enclosed by double quotes. The buffer,
// field name and value are borrowed and may overlap. A null value removes the
// field; failure returns -1, otherwise the result is the final text length.
int PutQuotedParameter(char* text, int capacity, const char* name,
                       const char* value);

}  // namespace nfs::net
