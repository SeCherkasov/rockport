#include "game/attrib/collections/array.h"

namespace nfs::attrib {

void* Array::ElementPointer(unsigned index) {
    if (index >= count) {
        return nullptr;
    }
    const unsigned stride = element_size;
    const unsigned shift = (flags >> 12) & 8u;
    const unsigned data = reinterpret_cast<unsigned>(this) + kArrayHeaderSize + shift;
    if (stride == 0) {
        return reinterpret_cast<void**>(data)[index];
    }
    return reinterpret_cast<void*>(data + index * stride);
}

unsigned Array::Count() const {
    return count;
}

}  // namespace nfs::attrib
