#include "core/hook.h"
#include "game/math/legacy/loaded_tyre.h"
#include "game/math/original_data/objects.h"
#include "game/math/response_tuning_storage.h"

namespace nfs::sweep47 {
void NFS_THISCALL Integrate_68e370(void* wheel, float step) {
    auto* const state = static_cast<unsigned char*>(wheel);
    const auto* const record = *reinterpret_cast<const unsigned char**>(state + 0x104);
    math::RacerTyreContext context{};
    context.driveRows = *reinterpret_cast<const void* const*>(record + 8);
    context.index = reinterpret_cast<const int*>(state + 0x10c);
    context.driveScale = reinterpret_cast<float*>(NFS_AT(data_008F8A90));
    context.brakeScale = reinterpret_cast<float*>(NFS_AT(data_008F8A94));
    context.responseRate = reinterpret_cast<float*>(NFS_AT(wheelResponseRate));
    context.lockSpeedScale = reinterpret_cast<float*>(NFS_AT(data_008F8FE0));
    context.lockTorqueScale = reinterpret_cast<float*>(NFS_AT(data_008F8FE4));
    math::StepUnloadedRacerTyre(wheel, context, step);
}
}
NFS_BIND_CODE(0x0068e370, nfs::sweep47::Integrate_68e370);
NFS_DIAGNOSTIC_CODE(0x0068e370, nfs::sweep47::Integrate_68e370);
