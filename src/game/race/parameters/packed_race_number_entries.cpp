#include "game/race/parameters/packed_race_number.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
unsigned short* NFS_THISCALL Pack_5ea390(unsigned short* self, float value) {
    *self = PackedRaceNumber::Encode(value);
    return self;
}
}
namespace nfs::attrib {
math::Calculation NFS_THISCALL UnpackDecimal_5de810(const void* self) {
    return race::PackedRaceNumber::Decode(*static_cast<const unsigned short*>(self));
}
int NFS_THISCALL UnpackDecimalToInt_5de880(void* self) {
    return race::PackedRaceNumber::DecodeInteger(*static_cast<const unsigned short*>(self));
}
}
namespace nfs::frontend {
unsigned PowerOfTen_51a040(unsigned exponent) { return race::PackedRaceNumber::PowerOfTen(exponent); }
unsigned Scale_527d40() { return race::PackedRaceNumber::RatioScale(); }
}
NFS_BIND_CODE(0x005ea390, nfs::race::Pack_5ea390);
NFS_DIAGNOSTIC_CODE(0x005ea390, nfs::race::Pack_5ea390);
NFS_BIND_CODE(0x005de810, nfs::attrib::UnpackDecimal_5de810);
NFS_DIAGNOSTIC_CODE(0x005de810, nfs::attrib::UnpackDecimal_5de810);
NFS_BIND_CODE(0x005de880, nfs::attrib::UnpackDecimalToInt_5de880);
NFS_DIAGNOSTIC_CODE(0x005de880, nfs::attrib::UnpackDecimalToInt_5de880);
NFS_BIND_CODE(0x0051a040, nfs::frontend::PowerOfTen_51a040);
NFS_DIAGNOSTIC_CODE(0x0051a040, nfs::frontend::PowerOfTen_51a040);
NFS_BIND_CODE(0x00527d40, nfs::frontend::Scale_527d40);
NFS_DIAGNOSTIC_CODE(0x00527d40, nfs::frontend::Scale_527d40);
NFS_BIND_CODE(0x0086ea10, nfs::race::PackedRaceNumber::ResetRatioScale);
NFS_DIAGNOSTIC_CODE(0x0086ea10, nfs::race::PackedRaceNumber::ResetRatioScale);
NFS_BIND_CODE(0x008752d0, nfs::race::PackedRaceNumber::ResetMinimumMantissa);
NFS_DIAGNOSTIC_CODE(0x008752d0, nfs::race::PackedRaceNumber::ResetMinimumMantissa);
NFS_BIND_CODE(0x008752f0, nfs::race::PackedRaceNumber::ResetMaximumMantissa);
NFS_DIAGNOSTIC_CODE(0x008752f0, nfs::race::PackedRaceNumber::ResetMaximumMantissa);
