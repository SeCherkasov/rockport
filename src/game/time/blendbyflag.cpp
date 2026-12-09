#include "game/time/gtimer.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self) {
    return static_cast<nfs::time::Timer*>(self)->Elapsed();
}
}

NFS_BIND_CODE(0x005ddec0, nfs::sweep09::BlendByFlag_5ddec0);
NFS_DIAGNOSTIC_CODE(0x005ddec0, nfs::sweep09::BlendByFlag_5ddec0);
