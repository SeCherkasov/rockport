#include "game/input/library/input_array.h"
#include "core/hook.h"

namespace nfs::input {
namespace {

template <class Destructor>
void DestroyReverse(unsigned char* base, unsigned stride, int count,
                    Destructor* destroy) {
    unsigned char* element = base + stride * count;
    for (int left = count - 1; left >= 0; --left) {
        element -= stride;
        destroy(element);
    }
}

} // namespace

void InputArrayView::DestroyElements(VoidDestructor* destroy) const {
    DestroyReverse(elements, stride, count, destroy);
}

void InputArrayView::DestroyElements(IntDestructor* destroy) const {
    DestroyReverse(elements, stride, count, destroy);
}

void NFS_STDCALL InputArrayView::DestroyNative(
    unsigned char* elements, unsigned stride, int count,
    VoidDestructor* destroy) {
    InputArrayView{elements, stride, count}.DestroyElements(destroy);
}

} // namespace nfs::input

NFS_BIND_CODE(0x007f1bf7, nfs::input::InputArrayView::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x007f1bf7, nfs::input::InputArrayView::DestroyNative);
