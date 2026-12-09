#pragma once
namespace nfs::audio {
// CARSFX_Shift::PublishLimit4D9F60 consumes the actual audio shift state.
constexpr int ShiftSoundLimit(int state) {return state==1?32767:0;}
}
