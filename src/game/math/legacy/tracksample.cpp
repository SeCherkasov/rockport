#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/scripts/fekeytrack.h"

// Sampling one animation track at a time.
//
// 0x005B9D10 answers with the value a track carries at the asked time. The
// track keeps its keys on a doubly linked list -- next at +0x04, previous at
// +0x08, the time of the key at +0x0C and its value from +0x10 -- and holds
// the value every key is measured against inline at +0x18.
//
// Three things pick the path: the byte at +0x03 says how the time is looked up
// (0 holds the last key, 1 wraps around the end of the track, 2 folds the time
// back), the byte at +0x00 says how wide the value is (one to four words, or a
// rotation), and the fraction between the two keys says whether an ends is
// taken whole or the two are blended.
//
// The image reaches the same three-way width switch from three places, and
// each place has its own jump table: 0x005BA178 for a track with no keys,
// 0x005BA190 for a blend, 0x005BA1A8 for an end taken whole.

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL Link_5ad5b0(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FirstKeyFn = void* NFS_THISCALL(void*);
using BlendWordFn = void(unsigned, unsigned, float, void*, void*);
using BlendPairFn = void(void*, void*, float, void*, void*);
using BlendTripleFn = void(void*, void*, float, void*, void*);
using BlendRotationFn = void(void*, void*, float, void*, void*);
using BlendQuadFn = void(void*, void*, float, void*, void*);
using ComposeFn = void* NFS_THISCALL(void*, void*, void*);
using CopyFourFn = void NFS_THISCALL(void*, void*);

// The three widths the jump tables order: one word, two, three, four.
constexpr unsigned char kWidthWord = 1;
constexpr unsigned char kWidthFloat = 2;
constexpr unsigned char kWidthPair = 3;
constexpr unsigned char kWidthTriple = 4;
constexpr unsigned char kWidthRotation = 5;
constexpr unsigned char kWidthQuad = 6;

// The length of a track lives in the low twenty-four bits of the word at +0x04.
int LengthOf(void* track) {
    return (At<int>(track, 0x4) << 8) >> 8;
}

// Both counts go through the coprocessor, the span is measured against the
// small constant at 0x008910CC, and the quotient is stored narrow -- so the
// slot is what rounds it, not the type.
float FractionOf(int numerator, int span) {
    if (!(static_cast<float>(span) > NFS_OBJ(sharedFloat1eMinus5))) {
        return 0.0f;
    }
    volatile float slot =
        static_cast<float>(numerator) / static_cast<float>(span);
    return slot;
}

}  // namespace

void SampleTrack_5b9d10(void* track, int time, void* result) {
    void* const carried = &At<unsigned char>(track, 0x18);

    // The key the fraction counts from. On the folding path the original never
    // writes it, and the zero it keeps is what the ends switch then reads; the
    // barrier is there so that stays visible in our code too.
    void* from = ::nfs::Opaque<void*>(nullptr);
    void* to = nullptr;
    float fraction = 0.0f;

    void* head = At<void*>(track, 0x30);
    if (At<unsigned char>(track, 0x2c) != 0) {
        head = ::nfs::frontend::FERefList::ResolveHead(
            static_cast<::nfs::frontend::FERefList*>(head));
    }
    if (head != nullptr) {
        int count = 0;
        for (void* node = head; node != nullptr; node = At<void*>(node, 0x4)) {
            ++count;
        }
        if (count != 0) {
            switch (At<unsigned char>(track, 0x3) & 0x7f) {
                case 0: {
                    to = ::nfs::frontend::FEKeyTrack::LookupDeltaKey(
                        static_cast<::nfs::frontend::FEKeyTrack*>(track), time);
                    if (to != nullptr) {
                        from = At<void*>(to, 0x8);
                        const int reached = At<int>(to, 0xc);
                        if (from == nullptr || time >= reached) {
                            fraction = 1.0f;
                        } else {
                            const int opened = At<int>(from, 0xc);
                            fraction =
                                FractionOf(time - opened, reached - opened);
                        }
                    }
                    break;
                }
                case 1: {
                    to = ::nfs::frontend::FEKeyTrack::LookupDeltaKey(
                        static_cast<::nfs::frontend::FEKeyTrack*>(track), time);
                    if (to != nullptr) {
                        const int reached = At<int>(to, 0xc);
                        if (reached < time) {
                            // Past the last key: the span closes on the first
                            // one, a whole track length away.
                            from = to;
                            to = ::nfs::Named<FirstKeyFn>(&::nfs::frontend::Link_5ad5b0)(track);
                            const int opened = At<int>(from, 0xc);
                            fraction = FractionOf(
                                time - opened,
                                LengthOf(track) + At<int>(to, 0xc) - opened);
                        } else if (reached == time) {
                            from = to;
                        } else {
                            from = At<void*>(to, 0x8);
                            if (from == nullptr) {
                                // Before the first key: the span opens on the
                                // last one, a whole track length back.
                                const int length = LengthOf(track);
                                from = ::nfs::frontend::FEKeyTrack::LookupKey(
                                    static_cast<::nfs::frontend::FEKeyTrack*>(track), length);
                                const int behind =
                                    length - At<int>(from, 0xc);
                                fraction = FractionOf(behind + time,
                                                      behind + reached);
                            } else {
                                const int opened = At<int>(from, 0xc);
                                fraction =
                                    FractionOf(time - opened, reached - opened);
                            }
                        }
                    }
                    break;
                }
                case 2: {
                    const int length = LengthOf(track);
                    const int folded = time > length ? length * 2 - time : time;
                    to = ::nfs::frontend::FEKeyTrack::LookupDeltaKey(
                        static_cast<::nfs::frontend::FEKeyTrack*>(track), folded);
                    break;
                }
                default:
                    break;
            }
        }
    }

    const unsigned char width = At<unsigned char>(track, 0x0);

    if (to == nullptr) {
        // Nothing to sample: the carried value is the answer.
        // Every one of these four paths reads the carried value whole before
        // it writes the first word of the answer, so a result that lies on top
        // of it still comes out right; the reads are kept ahead here for the
        // same reason.
        switch (width) {
            case kWidthWord:
            case kWidthFloat:
                At<unsigned>(result, 0x0) = At<unsigned>(carried, 0x0);
                break;
            case kWidthPair: {
                const unsigned second = At<unsigned>(carried, 0x4);
                const unsigned first = At<unsigned>(carried, 0x0);
                At<unsigned>(result, 0x0) = first;
                At<unsigned>(result, 0x4) = second;
                break;
            }
            case kWidthTriple: {
                const unsigned first = At<unsigned>(carried, 0x0);
                const unsigned second = At<unsigned>(carried, 0x4);
                const unsigned third = At<unsigned>(carried, 0x8);
                At<unsigned>(result, 0x0) = first;
                At<unsigned>(result, 0x4) = second;
                At<unsigned>(result, 0x8) = third;
                break;
            }
            case kWidthRotation:
            case kWidthQuad: {
                const unsigned fourth = At<unsigned>(carried, 0xc);
                const unsigned second = At<unsigned>(carried, 0x4);
                const unsigned third = At<unsigned>(carried, 0x8);
                const unsigned first = At<unsigned>(carried, 0x0);
                At<unsigned>(result, 0x0) = first;
                At<unsigned>(result, 0xc) = fourth;
                At<unsigned>(result, 0x4) = second;
                At<unsigned>(result, 0x8) = third;
                break;
            }
            default:
                break;
        }
        return;
    }

    if (fraction != 0.0f && fraction != NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        void* const opened = &At<unsigned char>(from, 0x10);
        void* const reached = &At<unsigned char>(to, 0x10);
        switch (width) {
            case kWidthWord:
                ::nfs::CodeAt<BlendWordFn>(0x005aeb00u)(At<unsigned>(from, 0x10),
                                                 At<unsigned>(to, 0x10),
                                                 fraction, carried, result);
                break;
            case kWidthFloat: {
                const float low = At<float>(from, 0x10);
                const float high = At<float>(to, 0x10);
                ::nfs::StoreWord(result, 0x0u,
                                 (high - low) * fraction + low +
                                 At<float>(carried, 0x0));
                break;
            }
            case kWidthPair:
                ::nfs::CodeAt<BlendPairFn>(0x005aeb60u)(opened, reached, fraction,
                                                 carried, result);
                break;
            case kWidthTriple:
                ::nfs::CodeAt<BlendTripleFn>(0x005aeba0u)(opened, reached, fraction,
                                                   carried, result);
                break;
            case kWidthRotation:
                ::nfs::CodeAt<BlendRotationFn>(0x005b54d0u)(opened, reached, fraction,
                                                     carried, result);
                break;
            case kWidthQuad:
                ::nfs::CodeAt<BlendQuadFn>(0x005aebf0u)(opened, reached, fraction,
                                                 carried, result);
                break;
            default:
                break;
        }
        return;
    }

    // One of the ends whole: the near one at zero, the far one at one.
    void* const taken = fraction == 0.0f ? &At<unsigned char>(from, 0x10)
                                         : &At<unsigned char>(to, 0x10);
    switch (width) {
        case kWidthWord:
            ::nfs::StoreWord(result, 0x0u,
                             At<int>(carried, 0x0) +
                             At<int>(taken, 0x0));
            break;
        case kWidthFloat:
            ::nfs::StoreWord(result, 0x0u,
                             At<float>(carried, 0x0) +
                             At<float>(taken, 0x0));
            break;
        case kWidthPair:
            ::nfs::StoreWord(result, 0x0u,
                             At<float>(carried, 0x0) +
                             At<float>(taken, 0x0));
            ::nfs::StoreWord(result, 0x4u,
                             At<float>(taken, 0x4) +
                             At<float>(carried, 0x4));
            break;
        case kWidthTriple:
            ::nfs::StoreWord(result, 0x0u,
                             At<float>(carried, 0x0) +
                             At<float>(taken, 0x0));
            ::nfs::StoreWord(result, 0x4u,
                             At<float>(taken, 0x4) +
                             At<float>(carried, 0x4));
            ::nfs::StoreWord(result, 0x8u,
                             At<float>(taken, 0x8) +
                             At<float>(carried, 0x8));
            break;
        case kWidthRotation: {
            unsigned char turned[0x10];
            void* const product =
                ::nfs::CodeAt<ComposeFn>(0x005ad0f0u)(taken, turned, carried);
            ::nfs::CodeAt<CopyFourFn>(0x0050d5f0u)(result, product);
            break;
        }
        case kWidthQuad:
            ::nfs::StoreWord(result, 0x8u,
                             At<int>(taken, 0x8) +
                             At<int>(carried, 0x8));
            ::nfs::StoreWord(result, 0x4u,
                             At<int>(taken, 0x4) +
                             At<int>(carried, 0x4));
            ::nfs::StoreWord(result, 0x0u,
                             At<int>(taken, 0x0) +
                             At<int>(carried, 0x0));
            ::nfs::StoreWord(result, 0xcu,
                             At<int>(taken, 0xc) +
                             At<int>(carried, 0xc));
            break;
        default:
            break;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005b9d10, nfs::math::SampleTrack_5b9d10);
NFS_DIAGNOSTIC_CODE(0x005b9d10, nfs::math::SampleTrack_5b9d10);
