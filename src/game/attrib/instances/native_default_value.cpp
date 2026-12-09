#include "game/attrib/instances/default_value.h"

#if defined(__x86_64__)
namespace nfs::copy {
// One live buffer for inlined missing-attribute reads and the fallback call.
// The payload size and alignment match the original zero storage at 0x9205E0.
alignas(16) constinit DefaultAttributeValueStorage defaultAttributeValueStorage{};
} // namespace nfs::copy
namespace nfs::attrib {
void* DefaultValuePtr(unsigned) { return kDefaultValue; }
} // namespace nfs::attrib
#endif
