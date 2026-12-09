#pragma once

namespace nfs::save {
// Signature operations over the serialized profile image.
struct ProfileSignature {
    static unsigned Sign(const void* data, void* output, unsigned size, const void* end);
    static bool Matches(const void* data, const void* expected, unsigned size);
};
}
