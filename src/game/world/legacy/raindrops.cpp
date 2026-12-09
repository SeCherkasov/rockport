#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/weather/rain_settings_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/rain.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// Set the rain up, one function at 0x0073C6B0.
//
// `mov esi,ecx` at 0x0073C6C5 with ecx not written before it -- the first write
// is `mov ecx,0x1` at 0x0073C70C -- and `ret 0x8` at the end, so it is thiscall
// over two stack arguments. Only the first is read (as a word at 0x0073C6D5 and
// as a byte at 0x0073C7E0); the second is never touched, which the `ret` says
// is there all the same.
//
// It fills three things. The header at +0x33D8..+0x3488 takes the drop count,
// the emitter's own numbers out of the block at 0x00904A20 and the texture
// 'RAINDROP' looked up through 0x00503400. Then 0x15E drops get a scattered
// place and a scattered fall, each one written twice -- once into the live
// slot at index this[0x298] and once into the one at this[0x29C], which is the
// previous frame's copy the trail is drawn from. Then twenty splashes at
// +0x36CC take a scattered place of their own and a height of -99999.9, which
// is the value that means "not splashing".
//
// The strides are the original's. The drops are sixteen bytes apart and start
// at index 0x2A of that array, which is why the two offsets differ by 0x2A --
// the second and third components are reached as +0x2A4 and +0x2A8 from the
// index taken 0x2A lower. The three flag bytes per drop are four bytes apart
// from +0x2E60.
//
// The scatter is the same shape at every one of its six places: a random
// number over the width, less half that width, plus a centre. The third
// component of a drop (0x0073C855) has no half-width term at all, and the
// third component of a splash (0x0073C934) is negated instead and has the
// centre taken off rather than added. `fsubp st(1),st` is `st(1) - st(0)`, so
// what is transcribed is the random less the half-width, not the other way
// round.
//
// The word at 0x0073C898 (`add eax,esi`) is dead -- the next instruction
// overwrites eax out of the frame -- and is not reproduced. The two zero words
// pushed at 0x0073C6BE and 0x0073C6BF are argument slots that nothing reads:
// `add esp,0xc` at 0x0073C746 clears them along with 0x00503400's one
// argument.
//
// 0x00460BF0 (bStringHash), 0x0045DA30 and 0x0045DA70 are ours, so they go
// through `CodeAt`: a call by name would reach our copy even on an address the
// module has yielded to a neighbouring plugin. 0x00503400 is still the game's.
// The two random helpers answer in st(0) and are taken as `long double`, which
// is what random.cpp already declares: the whole scatter stays on the register
// stack until the one `fstp` that lands it.
//
// The routing verdict for this address reads `math`, and it is worth saying
// why it is not followed: the whole of that evidence is the two calls to the
// scatter at 0x0045DA30/0x0045DA70, which random.cpp holds. A rain emitter
// that looks its texture up by name and places drops and splashes belongs to
// the world, not to the generator it scatters them with.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

using HashFn = unsigned(const char* text);
using LookupFn = void*(unsigned key);
using RandomBelowFn = unsigned(unsigned bound);
using RandomScaledFn = long double(float scale);

inline unsigned RandomBelow(unsigned bound) {
    return ::nfs::Named<RandomBelowFn>(&::nfs::math::RandomBelow)(bound);
}

inline long double RandomScaled(float scale) {
    return ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(scale);
}

// The scatter as the original writes it: a draw over the width, less half the
// width, plus the centre.
inline long double Scatter(unsigned widthAddress, unsigned centreAddress) {
    return (RandomScaled(Global<float>(widthAddress)) -
            Wide(Global<float>(widthAddress)) * Constant(NFS_AT_INT(sharedGeneralHalf))) +
           Global<float>(centreAddress);
}

inline float* Slot(void* self, int index) {
    return reinterpret_cast<float*>(reinterpret_cast<char*>(self) +
                                    (index << 4));
}

}  // namespace

// 0x0073C6B0.
// The second stack word is a float: every caller pushes 0x3F800000, and the
// body never reads [ebp+0xc]. Naming it `int` would make our own call sites
// push 1 where the original pushes 1.0f.
void NFS_THISCALL Rain_Init(void* self, int stream, float /*unused*/) {
    auto* const rain = static_cast<Rain*>(self);
    // 0x0073C6C7.
    rain->field_3404 = ::nfs::CodeAt<LookupFn>(0x00503400u)(
        ::nfs::Named<HashFn>(&::nfs::str::Hash)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B4A8C))));

    At<int>(self, 0x33d8) = 0x15e;
    At<int>(self, 0x33dc) = 0;
    At<int>(self, 0x33e4) = 0;
    rain->field_33e0 = 0;
    rain->field_33e8 = 0;

    // 0x0073C700 reads the count back out of the field it has just written.
    const int drops = At<int>(self, 0x33d8);
    At<int>(self, 0x298) = 0;
    At<int>(self, 0x29c) = 1;
    At<int>(self, 0x33dc + stream * 4) = drops;

    rain->field_33f4 = NFS_OBJ(data_00904A80, .field_00);
    rain->field_33fc = 1.0f;
    rain->field_3400 = 1.0f;
    rain->field_33f8 =
        Wide(NFS_OBJ(data_00904A80, .field_00)) * Constant(NFS_AT_INT(sharedGeneralHalf));

    rain->field_3420 = Global<float>(NFS_AT(data_00904A90));
    rain->field_3424 = NFS_OBJ(data_00904A94);
    rain->field_3428 = NFS_OBJ(data_00904A98, .field_00);

    rain->field_3440 = Global<float>(NFS_AT(data_00904A20));
    rain->field_3444 = NFS_OBJ(data_00904A24);
    rain->field_3448 = NFS_OBJ(data_00904A28);

    rain->field_3460 = NFS_OBJ(data_00904A2C, .field_00);
    rain->field_3468 = 1;
    rain->field_34a4 = 0;
    At<int>(self, 0x3480) = 0;
    At<int>(self, 0x3484) = 0;
    At<int>(self, 0x3488) = 0;

    // 0x0073C7C8.
    if (At<int>(self, 0x33d8) > 0) {
        int step = 0x2a;
        unsigned char* marker = reinterpret_cast<unsigned char*>(self) + 0x2e61;
        int index = 0;
        do {
            marker[-1] = 2;
            marker[0] = static_cast<unsigned char>(stream);
            marker[1] = static_cast<unsigned char>(RandomBelow(2));

            // 0x0073C7F3.
            Slot(self, At<int>(self, 0x298) + step)[0] =
                Scatter(NFS_AT_INT(data_00904A60), NFS_AT_INT(data_00904A6C));

            // 0x0073C821 and 0x0073C855, both reached from the index taken
            // 0x2A lower and then offset back by 0x2A4 and 0x2A8.
            float* const low = Slot(self, At<int>(self, 0x298) + step - 0x2a);
            *reinterpret_cast<float*>(reinterpret_cast<char*>(low) + 0x2a4) =
                Scatter(NFS_AT_INT(data_00904A64), NFS_AT_INT(bss_009B0A34));

            float* const low2 = Slot(self, At<int>(self, 0x298) + step - 0x2a);
            *reinterpret_cast<float*>(reinterpret_cast<char*>(low2) + 0x2a8) =
                RandomScaled(RainDropHeightSpan()) +
                NFS_OBJ(rainDropHeightBias);

            // 0x0073C87C. All three components are read before any of them is
            // written back, which is the original's order.
            const float* const from = Slot(self, At<int>(self, 0x298) + step);
            float* const to = Slot(self, At<int>(self, 0x29c) + step);
            const float first = from[0];
            const float second = from[1];
            const float third = from[2];
            to[1] = second;
            to[0] = first;
            to[2] = third;

            ++index;
            marker += 4;
            step += 2;
        } while (index < At<int>(self, 0x33d8));
    }

    // 0x0073C8CB. Two passes of ten splashes, the second carrying on from
    // where the first stopped, and each pass reading one width triple further
    // along and one centre word further along.
    float* out = reinterpret_cast<float*>(reinterpret_cast<char*>(self) +
                                          0x36cc);
    const float* centre =
        reinterpret_cast<const float*>(reinterpret_cast<char*>(self) + 0x3460);
    const float* width =
        reinterpret_cast<const float*>(reinterpret_cast<char*>(self) + 0x3444);

    for (int pass = 2; pass != 0; --pass) {
        for (int splash = 10; splash != 0; --splash) {
            out[-1] = RandomScaled(width[-1]) -
                      Wide(width[-1]) * Constant(NFS_AT_INT(sharedGeneralHalf));
            out[0] = RandomScaled(width[0]) -
                     Wide(width[0]) * Constant(NFS_AT_INT(sharedGeneralHalf));
            // 0x0073C93C stores the "not splashing" height as a word.
            out[2] = -99999.8984375f;
            out[1] = -RandomScaled(width[1]) - centre[0];
            out += 4;
        }
        centre += 1;
        width += 4;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073c6b0, nfs::world::Rain_Init);
NFS_DIAGNOSTIC_CODE(0x0073c6b0, nfs::world::Rain_Init);
