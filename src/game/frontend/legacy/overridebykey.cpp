#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// OverrideByKey, EA library unit 02.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A3B20. Four keys answered with all ones instead of what was handed in,
// and only while the flag word says the world is held. Bit five or bit fifteen
// is enough on their own; the lowest bit answers the other way about.
unsigned NFS_STDCALL OverrideByKey_7a3b20(unsigned key, unsigned fallback) {
    if (key != 0x72619778u && key != 0x911c0a4bu && key != 0xb205316cu &&
        key != 0x480df13fu) {
        return fallback;
    }
    const void* const holder = Global<const void*>(NFS_AT(bss_0091CF90));
    const unsigned bits = At<unsigned>(holder, 0x12c);
    if (((bits >> 5) & 0x1u) != 0u) {
        return 0xffffffffu;
    }
    if (((bits >> 15) & 0x1u) != 0u) {
        return 0xffffffffu;
    }
    if ((bits & 0x1u) == 0u) {
        return fallback;
    }
    return 0xffffffffu;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3b20, nfs::frontend::OverrideByKey_7a3b20);
NFS_DIAGNOSTIC_CODE(0x007a3b20, nfs::frontend::OverrideByKey_7a3b20);
