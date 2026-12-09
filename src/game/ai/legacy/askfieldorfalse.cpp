#include "core/fill.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"

namespace nfs::shape8 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The question is put to whatever the field holds, and an empty field answers
// no on its own.
template <unsigned Field, unsigned Target>
unsigned char NFS_THISCALL AskFieldOrFalse(void* self, void* a) {
    void* field = At<void*>(self, Field);
    if (field == nullptr) {
        return 0;
    }
    return CodeAt<unsigned char NFS_THISCALL(void*, void*)>(Target)(field,
                                                                        a);
}

// Three words of nothing and a fourth out of the image. The original keeps the
// object in eax from its first instruction, so it comes back as the answer.
template <unsigned Fourth>
void* NFS_THISCALL ConstructThreeZeroAndConst(void* self) {
    At<unsigned>(self, 0) = 0u;
    At<unsigned>(self, 4) = 0u;
    At<unsigned>(self, 8) = 0u;
    At<unsigned>(self, 0xc) = []() -> unsigned {
        {
            static_assert(Fourth == 0x00890978u);
            return NFS_AT(sharedZeroSentinel);
        }
    }();
    return self;
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x00406630, nfs::shape8::AskFieldOrFalse<0xcu, 0x6f25e0u>);
NFS_DIAGNOSTIC_CODE(0x00406630, nfs::shape8::AskFieldOrFalse<0xcu, 0x6f25e0u>);
NFS_BIND_CODE(0x0040ae10, nfs::shape8::ConstructThreeZeroAndConst<0x890978u>);
NFS_DIAGNOSTIC_CODE(0x0040ae10, nfs::shape8::ConstructThreeZeroAndConst<0x890978u>);

}  // namespace
