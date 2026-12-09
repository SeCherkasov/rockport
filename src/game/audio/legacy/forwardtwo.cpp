#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

// Two arguments handed on unchanged; the caller of the original cleans them and
// so does the target.
template <unsigned Target>
unsigned NFS_STDCALL ForwardTwo(void* a, void* b) {
    return CodeAt<unsigned(void*, void*)>(Target)(a, b);
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x004b2280, nfs::shape5::ForwardTwo<0x81cd74u>);
NFS_DIAGNOSTIC_CODE(0x004b2280, nfs::shape5::ForwardTwo<0x81cd74u>);

}  // namespace
