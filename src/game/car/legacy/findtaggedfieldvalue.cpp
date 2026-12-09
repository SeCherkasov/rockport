#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/parts/carpart.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep03 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// Tagged-value search over a per-slot short-count / short-index table.

// 0x0074d190 / 0x0074d130
template <unsigned Magic, bool TakeAbs>
int NFS_THISCALL FindTaggedFieldValue(void* self) {
    auto* const obj = static_cast<::nfs::car::CarPart*>(self);
    short raw_tag = obj->field_a;
    if (raw_tag == static_cast<short>(0xFFFF)) {
        return 0;
    }
    unsigned char* desc = *reinterpret_cast<unsigned char**>(NFS_AT_INT(bss_009B09D4));
    unsigned char* counts = *reinterpret_cast<unsigned char**>(desc + 0x14);
    unsigned tag = static_cast<unsigned short>(raw_tag);
    int esi = *reinterpret_cast<short*>(counts + tag * 2);
    unsigned char* elem = counts + tag * 2;
    if (esi <= 0) {
        return 0;
    }
    unsigned char* edi = *reinterpret_cast<unsigned char**>(desc + 0x1C);
    unsigned char* sub = elem + 2;
    int idx = 0;
    for (;;) {
        int sub_index = *reinterpret_cast<short*>(sub);
        unsigned char* candidate = edi + static_cast<unsigned>(sub_index) * 8;
        if (*reinterpret_cast<unsigned*>(candidate) == Magic) {
            if (candidate == nullptr) {
                return 0;
            }
            int value = *reinterpret_cast<int*>(candidate + 4);
            if (TakeAbs && value < 0) {
                value = static_cast<int>(0u - static_cast<unsigned>(value));
            }
            return value;
        }
        ++idx;
        sub += 2;
        if (idx >= esi) {
            return 0;
        }
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x0074d190, nfs::sweep03::FindTaggedFieldValue<0x1b0ea1a9u, true>);
NFS_DIAGNOSTIC_CODE(0x0074d190, nfs::sweep03::FindTaggedFieldValue<0x1b0ea1a9u, true>);
