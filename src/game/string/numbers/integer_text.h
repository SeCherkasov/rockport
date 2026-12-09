#pragma once

namespace nfs::str::numbers {
// The caller supplies storage and radix. Negation uses unsigned arithmetic,
// including the minimum signed value; no range or capacity policy is added.
char* FormatSigned(int value, char* buffer, unsigned radix);
}  // namespace nfs::str::numbers
