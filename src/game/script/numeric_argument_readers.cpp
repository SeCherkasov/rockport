#include "game/script/speedscript.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "game/script/original_data/objects.h"

namespace nfs::script {
long double bStrToFloat_461020(const char* text);

// Classify signed token bytes before conversion; diagnostics retain the token
// and obtain the parser position only on the failure path.
int NFS_THISCALL SpeedScript::ReadNumberArgument(void* self) {
    const char* const token = ReadArgument(self);
    if (token == nullptr) {
        return 0;
    }

    const signed char first = static_cast<signed char>(token[0]);
    bool looksNumeric;
    if (first == '0' && token[1] == 'x') {
        looksNumeric = true;
    } else {
        looksNumeric = (first >= 0x30 && first <= 0x39) || (first == '-');
    }

    if (!looksNumeric) {
        LogFormat(self, reinterpret_cast<const char*>(NFS_AT_INT(rdata_00894414)),
                  token, GetPositionName(self));
        return 0;
    }
    return nfs::str::ToLong(token);
}

// The scalar result stays wide. Each vector reads every component into its
// existing F32 local before publishing any destination element.
long double NFS_THISCALL SpeedScript::ReadFloatArgument(void* self) {
    return ::nfs::Named<long double(const char*)>(&bStrToFloat_461020)(ReadArgument(self));
}

void NFS_THISCALL SpeedScript::ReadVector2Argument(void* self, float* out) {
    const float first = SpeedScript::ReadFloatArgument(self);
    const float second = SpeedScript::ReadFloatArgument(self);
    out[0] = first;
    out[1] = second;
}

float* NFS_THISCALL SpeedScript::ReadVector3Argument(void* self, float* out) {
    const float first = SpeedScript::ReadFloatArgument(self);
    const float second = SpeedScript::ReadFloatArgument(self);
    const float third = SpeedScript::ReadFloatArgument(self);
    out[0] = first;
    out[1] = second;
    out[2] = third;
    return out;
}

void NFS_THISCALL SpeedScript::ReadVector4Argument(void* self, float* out) {
    const float first = SpeedScript::ReadFloatArgument(self);
    const float second = SpeedScript::ReadFloatArgument(self);
    const float third = SpeedScript::ReadFloatArgument(self);
    const float fourth = SpeedScript::ReadFloatArgument(self);
    out[0] = first;
    out[1] = second;
    out[2] = third;
    out[3] = fourth;
}

} // namespace nfs::script

NFS_BIND_CODE(0x00464b40, nfs::script::SpeedScript::ReadNumberArgument);
NFS_DIAGNOSTIC_CODE(0x00464b40, nfs::script::SpeedScript::ReadNumberArgument);
NFS_BIND_CODE(0x00464bd0, nfs::script::SpeedScript::ReadFloatArgument);
NFS_DIAGNOSTIC_CODE(0x00464bd0, nfs::script::SpeedScript::ReadFloatArgument);
NFS_BIND_CODE(0x00464be0, nfs::script::SpeedScript::ReadVector2Argument);
NFS_DIAGNOSTIC_CODE(0x00464be0, nfs::script::SpeedScript::ReadVector2Argument);
NFS_BIND_CODE(0x00464c20, nfs::script::SpeedScript::ReadVector3Argument);
NFS_DIAGNOSTIC_CODE(0x00464c20, nfs::script::SpeedScript::ReadVector3Argument);
NFS_BIND_CODE(0x00464c80, nfs::script::SpeedScript::ReadVector4Argument);
NFS_DIAGNOSTIC_CODE(0x00464c80, nfs::script::SpeedScript::ReadVector4Argument);
