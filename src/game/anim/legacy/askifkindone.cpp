#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The question is only worth asking of a field of one particular kind; anything
// else answers with a number out of the image. The original loads that number
// first and throws it away again on the path where it does ask, which is the
// one place a returned float is visible in the shape of the code.
template <unsigned Field, auto Fallback, unsigned Second, unsigned Target>
float NFS_THISCALL AskIfKindOne(void* self, void* a) {
    void* field = At<void*>(self, Field);
    if (field == nullptr || At<int>(field, 0x10) != 1) {
        return *reinterpret_cast<const float*>(Fallback.Address());
    }
    // The target takes the object in ecx and reads [ecx+0x14] over again for
    // itself; the original never loads ecx before `call 0x00446750` at
    // 0x00449FE3, because its own `this` is still there -- nothing between the
    // entry and the call writes ecx. Declared stdcall the object never arrives,
    // and the target dereferences whatever GCC happened to leave in ecx.
    return CodeAt<float NFS_THISCALL(void*, void*, void*)>(Target)(
        self, At<void*>(field, Second), a);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x00449fc0, nfs::shape10::AskIfKindOne<0x14u, NFS_COPY_LOCATION(rdata_00893714), 0x68u, 0x446750u>);
NFS_DIAGNOSTIC_CODE(0x00449fc0, nfs::shape10::AskIfKindOne<0x14u, NFS_COPY_LOCATION(rdata_00893714), 0x68u, 0x446750u>);
NFS_BIND_CODE(0x0044a1b0, nfs::shape10::AskIfKindOne<0x14u, NFS_COPY_LOCATION(rdata_00893714), 0x64u, 0x446d70u>);
NFS_DIAGNOSTIC_CODE(0x0044a1b0, nfs::shape10::AskIfKindOne<0x14u, NFS_COPY_LOCATION(rdata_00893714), 0x64u, 0x446d70u>);

}  // namespace
