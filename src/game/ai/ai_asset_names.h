#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

using FleePursuitGoalNameStorage = char[20];
using GpsNameStorage = char[4];
using CopSuvLightNameStorage = char[8];
using CopSuvNameStorage = char[8];
using CopCrossNameStorage = char[12];
using CopSportHenchNameStorage = char[16];
using AiActionNameStorage = char[12];
using CopMidsizeNameStorage = char[12];
using CopHelicopterNameStorage = char[8];

namespace raw {
extern unsigned char fleePursuitGoalName[] __asm__("fleePursuitGoalName");
extern unsigned char gpsName[] __asm__("gpsName");
extern unsigned char copSuvLightName[] __asm__("copSuvLightName");
extern unsigned char copSuvName[] __asm__("copSuvName");
extern unsigned char copCrossName[] __asm__("copCrossName");
extern unsigned char copSportHenchName[] __asm__("copSportHenchName");
extern unsigned char aiActionName[] __asm__("aiActionName");
extern unsigned char copMidsizeName[] __asm__("copMidsizeName");
extern unsigned char copHelicopterName[] __asm__("copHelicopterName");
}  // namespace raw

namespace at {
inline constexpr unsigned fleePursuitGoalName = 0x00891188u;
inline constexpr unsigned gpsName = 0x008911A4u;
inline constexpr unsigned copSuvLightName = 0x00891230u;
inline constexpr unsigned copSuvName = 0x00891238u;
inline constexpr unsigned copCrossName = 0x00891240u;
inline constexpr unsigned copSportHenchName = 0x0089124Cu;
inline constexpr unsigned aiActionName = 0x008912E4u;
inline constexpr unsigned copMidsizeName = 0x008915D0u;
inline constexpr unsigned copHelicopterName = 0x008915DCu;
}  // namespace at

}  // namespace nfs::copy
