#include "game/net/quantizers/quantizer_descriptor.h"
#include "game/string/string.h"
#if defined(__i386__)
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::net {
// Native 0x78A550 initializes the floating fields before clearing the name.
void QuantizerDescriptor14C::Initialize() {
    auto* const fields = static_cast<volatile QuantizerDescriptor14C*>(this);
    fields->field_12c = 0;
    fields->field_130 = 0;
    fields->field_134 = 0;
    fields->field_138 = 0;
    fields->field_13c = 0;
    fields->field_140 = 0;
    fields->field_144 = 0;
    fields->field_148 = 0;
#if defined(__i386__)
    str::Copy(reinterpret_cast<char*>(this),
        reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel)));
#else
    str::Copy(reinterpret_cast<char*>(this), "");
#endif
}
}  // namespace nfs::net
