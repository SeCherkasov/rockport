#include "core/hook.h"
#include "game/frontend/legacy/blankrecord.h"

// zFe2.obj: a four-byte record put in its empty state. Reached by
// 0x00565FE0 (frontend/fe2helpers.cpp), 0x00599290
// (frontend/fe2helpers5.cpp) and 0x005992E0 (frontend/ingamecamera.cpp).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00565FB0, 15 bytes. The byte +0 becomes 0xFF, the byte +1 and the word
// +2 zero; answers this. Thiscall, `ret`.
void* NFS_THISCALL Blank_565fb0(void* self) {
    At<unsigned char>(self, 0x0) = 0xff;
    At<unsigned char>(self, 0x1) = 0;
    At<unsigned short>(self, 0x2) = 0;
    return self;
}

// The array iterator calls the original bare return with the element in ECX.
__attribute__((naked, noipa))
void NFS_THISCALL DestroyBlankRecord(void*) {
    asm volatile("ret");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00565fb0, nfs::frontend::Blank_565fb0);
NFS_DIAGNOSTIC_CODE(0x00565fb0, nfs::frontend::Blank_565fb0);
NFS_BIND_CODE(0x00565fc0, nfs::frontend::DestroyBlankRecord);
NFS_DIAGNOSTIC_CODE(0x00565fc0, nfs::frontend::DestroyBlankRecord);
