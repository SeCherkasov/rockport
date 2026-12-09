#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/render/geometry/frame_arena.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/legacy/rain.h"
#include "game/math/matrices/matrix.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
void NormaliseThree(float* result, const float* source);;
using NormaliseThreeFn = void(float* result, const float* source);;
void CrossIntoFirst(float* result, const float* left, const float* right);;
using CrossIntoFirstFn = void(float* result, const float* left, const float* right);;
}  // namespace nfs::math
namespace nfs::render {
void* NFS_THISCALL ConstructDefaults_6c10e0(void* self);;
using ConstructDefaults_6c10e0Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL ClearByteThenBind_6d1f60(void* self);;
using ClearByteThenBind_6d1f60Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Rain, zWorld.obj.

// 0x0074ACC0, 831 bytes. thiscall: the object arrives in ecx (`mov esi,ecx` at
// 0x0074ACD6) and the body ends on a bare `ret` at 0x0074AFFE, so nothing is
// taken off the stack and the object is the only argument.
//
// Four gates open the body, and each of them returns without doing anything:
// two words that must not be zero (0x008F86E4 and 0x00904AD0), a third that
// must be exactly six (0x00925E90), and a field of the object at +0x284.
//
// What follows is drawn rather than computed. A point is lifted out of the
// frame at [[self+0x288]+0x40]+0x50 and carried through the matrix at
// self+0x3650 by 0x006BD940, which is the argument shuffler in front of the
// `D3DXVec3Transform` import thunk at 0x007E7D6A: it hands (out, vector,
// matrix) to the import from its own (out, matrix, vector). The import answers
// a `D3DXVECTOR4`, sixteen bytes with 1.0f in the fourth, so the buffer here
// is four floats wide even though only three are read back.
//
// A block then comes from the bump allocator at 0x00405ED0 (one unit of sixty
// four bytes) and is seeded from self+0x3610 by 0x00445090. A null block ends
// the body, the same way the four gates do.
//
// The outer walk runs exactly once: the counter starts at zero and the test at
// 0x0074AFE7 is `cmp eax,1` with `jl` after the increment. It is written out
// as it stands because the byte compared against it inside -- [walk+1] against
// the outer counter at 0x0074ADE3 -- is what selects the entries of the inner
// walk, and that comparison is not the constant it looks like.
//
// The inner walk goes over the [self+0x33D8] entries at self+0x2E60, four
// bytes each, with a second index stepping by two from 0x2A. An entry is taken
// when its first byte is zero and its second equals the outer counter. For
// such an entry the difference of two positions (self + ([self+0x29C]+index)*16
// and self + ([self+0x298]+index)*16) is normalised by 0x0045F490, crossed with
// the carried point by 0x0045F7C0, and the two results are scaled: the cross by
// [self+index*16+0x3420], the direction by [self+index*16+0x3424] + [self+0x3690].
// The sum is left wide -- the original never stores it -- while each of the six
// products is rounded where its `fstp` stands.
//
// The record built at [esp+0x70] is 0x4C bytes: that is what 0x006C10E0 clears
// (its last store is at +0x48) and what 0x006D1E30 reads back (the same span).
// It carries the anchor position at +0x00, a colour word from self+0x3550 at
// +0x10, the cross at +0x30 and the direction at +0x40; the pair at +0x18 and
// +0x20 is swapped, and +0x14 and +0x1C take (index mod ten) * 0.1 with and
// without one more tenth added. Emission is 0x006D1E30, and 0x006D1F60 closes
// the round whether or not the inner walk ran.
//
// The first byte of the entry is read twice -- once before the three calls at
// 0x0074ADEF and once after them at 0x0074AE6B -- and both reads are written
// out, because the calls in between are free to have changed it.
//
// Three-word copies here are word copies, where the original moves one word
// through a register and passes the other two through st(0). The two forms
// differ only on a signalling NaN, which none of these can be: every component
// comes either out of `fsub` inside 0x004102F0 or out of the import, and both
// quiet it already.

namespace nfs::world {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* GlobalObject(unsigned address) {
    return ::nfs::OpaqueAt<unsigned char>(address);
}

template <class T>
inline T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void* Field(void* base, int offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x006BD940: cdecl, bare `ret`, three words; it forwards to the stdcall
// import thunk with the second and third swapped.
using TransformFn = void* (float* placed, void* basis, const float* point);

// 0x00405ED0: cdecl, bare `ret`, one word; answers the block or null.

// 0x006C1120: thiscall, `ret 0x10`; answers a byte.
using BeginFn = unsigned char NFS_THISCALL(void* self, void* first, void* second,
                                           void* third, void* fourth);

// 0x006C10E0: thiscall, bare `ret`, no stack words.
using ClearFn = void* NFS_THISCALL (void* record);

// 0x004102F0: thiscall, `ret 0x8`; the first stack word is the answer's place
// and the second the right operand. It answers that place in eax.
using SubtractFn = float* NFS_THISCALL(void* self, float* result, void* other);

// 0x0045F490: cdecl, bare `ret`, two words (result, source).
using NormalizeFn = void(float* result, float* source);

// 0x0045F7C0: cdecl, bare `ret`, three words (result, first, second).
using CrossFn = void(float* result, float* first, float* second);

// 0x006D1E30: thiscall, `ret 0x4`.
using EmitFn = void NFS_THISCALL(void* self, void* record);

// 0x006D1F60: thiscall, bare `ret`, no stack words.
using FinishFn = void* NFS_THISCALL (void* self);

}  // namespace

void NFS_THISCALL Step_74acc0(void* self) {
    auto* const rain = static_cast<Rain*>(self);
    if (RainUpdatesEnabled() == 0u) {
        return;
    }
    if (Global<const unsigned>(NFS_AT(data_00904AD0)) == 0u) {
        return;
    }
    if (Global<const int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return;
    }
    if (At<void*>(self, 0x284) == nullptr) {
        return;
    }

    void* const frame = At<void*>(rain->field_288, 0x40);
    float placed[4];
    ::nfs::StoreWord(placed, 0x0, LoadWord(frame, 0x50));
    ::nfs::StoreWord(placed, 0x4, LoadWord(frame, 0x54));
    ::nfs::StoreWord(placed, 0x8, LoadWord(frame, 0x58));
    ::nfs::CodeAt<TransformFn>(0x006bd940u)(placed, Field(self, 0x3650), placed);

    void* const block = ::nfs::render::FrameArena::AllocateMatrices(1u);
    if (block == nullptr) {
        return;
    }
    ::nfs::math::CopyMatrixInto(block, Field(self, 0x3610));

    const unsigned total = At<unsigned>(self, 0x33d8);
    void* const sink = GlobalObject(NFS_AT(bss_009877CC));

    void* lanes = Field(self, 0x3404);
    int round = 0;
    do {
        if (At<void*>(lanes, -0x28) != nullptr) {
            if (::nfs::CodeAt<BeginFn>(0x006c1120u)(
                    sink, rain->field_288, At<void*>(lanes, 0), block,
                    At<void*>(self, 0x284)) == 0u) {
                return;
            }

            if (total != 0u) {
                void* walk = Field(self, 0x2e60);
                unsigned index = 0x2au;
                unsigned seen = 0u;
                do {
                    alignas(4) unsigned char record[0x4c];
                    ::nfs::Named<::nfs::render::ConstructDefaults_6c10e0Fn>(&::nfs::render::ConstructDefaults_6c10e0)(record);

                    const unsigned lane = At<unsigned char>(walk, 1);
                    if (lane == static_cast<unsigned>(round) &&
                        At<unsigned char>(walk, 0) == 0u) {
                        void* const head = Field(
                            self,
                            static_cast<int>((At<unsigned>(self, 0x298) + index) << 4));
                        void* const tail = Field(
                            self,
                            static_cast<int>((At<unsigned>(self, 0x29c) + index) << 4));

                        float apart[3];
                        float* const gap =
                            ::nfs::CodeAt<SubtractFn>(0x004102f0u)(tail, apart, head);

                        float along[3];
                        ::nfs::StoreWord(along, 0x0, LoadWord(gap, 0x0));
                        ::nfs::StoreWord(along, 0x4, LoadWord(gap, 0x4));
                        ::nfs::StoreWord(along, 0x8, LoadWord(gap, 0x8));
                        ::nfs::Named<::nfs::math::NormaliseThreeFn>(&::nfs::math::NormaliseThree)(along, along);

                        float across[3];
                        ::nfs::Named<::nfs::math::CrossIntoFirstFn>(&::nfs::math::CrossIntoFirst)(across, placed, along);

                        const unsigned char again = At<unsigned char>(walk, 0);

                        const float reach =
                            At<float>(self, 0x3420 + static_cast<int>(lane) * 16);
                        across[0] = Narrow(Wide(across[0]) * reach);
                        across[1] = Narrow(Wide(across[1]) * reach);
                        across[2] = Narrow(Wide(across[2]) * reach);

                        const long double spread =
                            Wide(At<float>(self,
                                           0x3424 + static_cast<int>(lane) * 16)) +
                            rain->field_3690;
                        along[0] = Narrow(Wide(along[0]) * spread);
                        along[1] = Narrow(Wide(along[1]) * spread);
                        along[2] = Narrow(Wide(along[2]) * spread);

                        if (again == 0u) {
                            void* const anchor = Field(
                                self, static_cast<int>(
                                          (At<unsigned>(self, 0x298) + index) << 4));

                            ::nfs::StoreWord(record, 0x10, rain->field_3550);
                            ::nfs::StoreWord(record, 0x00, LoadWord(anchor, 0x0));
                            ::nfs::StoreWord(record, 0x04, LoadWord(anchor, 0x4));
                            ::nfs::StoreWord(record, 0x08, LoadWord(anchor, 0x8));
                            ::nfs::StoreWord(record, 0x30, across[0]);
                            ::nfs::StoreWord(record, 0x34, across[1]);
                            ::nfs::StoreWord(record, 0x38, across[2]);
                            ::nfs::StoreWord(record, 0x40, along[0]);
                            ::nfs::StoreWord(record, 0x44, along[1]);
                            ::nfs::StoreWord(record, 0x48, along[2]);

                            const long double portion =
                                static_cast<long double>(seen % 10u) *
                                Global<const float>(NFS_AT(earlySharedFloat0p1));
                            const float part = Narrow(portion);
                            const float whole =
                                Narrow(Wide(Global<const float>(NFS_AT(earlySharedFloat0p1))) + portion);

                            const unsigned low = LoadWord(record, 0x18);
                            const unsigned high = LoadWord(record, 0x20);
                            ::nfs::StoreWord(record, 0x18, high);
                            ::nfs::StoreWord(record, 0x1c, part);
                            ::nfs::StoreWord(record, 0x14, whole);
                            ::nfs::StoreWord(record, 0x20, low);

                            ::nfs::CodeAt<EmitFn>(0x006d1e30u)(sink, record);
                        }
                    }

                    ++seen;
                    walk = Field(walk, 4);
                    index += 2u;
                } while (seen < total);
            }

            ::nfs::Named<::nfs::render::ClearByteThenBind_6d1f60Fn>(&::nfs::render::ClearByteThenBind_6d1f60)(sink);
        }

        ++round;
        lanes = Field(lanes, 4);
    } while (round < 1);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074acc0, nfs::world::Step_74acc0);
NFS_DIAGNOSTIC_CODE(0x0074acc0, nfs::world::Step_74acc0);
