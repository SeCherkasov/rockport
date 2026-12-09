#include "core/hook.h"
#include "core/original.h"

// A float held between two bounds, from the audio block between 0x0081DA00
// and 0x0081FA00 (audio/devicetables.cpp holds its neighbours 0x0081EB58
// and 0x0081EC32).

namespace nfs::audio {

// 0x0081EBF9, 44 bytes (the database range of 57 bytes also holds a second
// body at 0x0081EC25, see the log). cdecl, three float words, bare `ret`,
// the answer in st(0) loaded straight from one of the argument slots, so
// it is exactly a float. Nothing calls it and no table holds it.
//
// 0x0081EBFF: `fcomp` of the value against the low bound, `test ah,0x5`
//   with `jp`: the jump is taken unless value < low (ordered), so the low
//   bound is answered only then and a NaN goes on.
// 0x0081EC11: against the high bound, `test ah,0x41` with `jne`: the jump
//   (answer the value) is taken on less, equal or unordered, so the high
//   bound is answered only when value > high (ordered).
// No register argument: `fnstsw ax` writes ax before `test ah` reads it.
float Clamp_81ebf9(float value, float low, float high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ebf9, nfs::audio::Clamp_81ebf9);
NFS_DIAGNOSTIC_CODE(0x0081ebf9, nfs::audio::Clamp_81ebf9);
