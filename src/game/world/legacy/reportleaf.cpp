#include "game/render/scene/scene_view_layout.h"
#include "game/file/archives/chunk_registration.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
// Reporting one leaf of the region tree to the listener walking it.
//
// 0x00729120 is the leaf half of the walk the bodies in
// src/game/world/scenery/scenery.cpp perform: 0x00729600 reports every leaf an object
// holds, 0x00729640 walks the tree with a stack in its frame and 0x00729760
// walks it by recursion; all three end here, and all three are the only
// callers. That is what puts this body in `world`.
//
// The leaf is a sixty-four byte record at [self+0x20] + leaf*64. Four things
// are asked of it in order, and any of them ends the report:
//
//  * the listener's bit in the set at [self+0x30], indexed by the record's
//    group word at +0x1C and by the listener's own number at +0xC4;
//  * the record's flags at +0x18 against the listener's mask at +0x84;
//  * the frustum, when the state handed down is exactly one;
//  * how much of the listener's cone the record fills, which 0x00729060
//    answers as a small integer and which every branch below has its own
//    floor for.
//
// What is reported is one of three drawables held by the instance at
// [self+0x18] + record[+0x3E]*72 -- +0x28, +0x30 or +0x34 -- and which of
// them is chosen is the whole middle of the body. The entry written into the
// listener's list at +0x8C is twelve bytes: the drawable with the state added
// into its low bits, a second word, and the record.
//
// The long tail is the path a record WITHOUT the +0x200 flag takes: a fresh
// block from the bump allocator carries a matrix unpacked out of the record,
// and then -- only for the two named frustums -- every probe hanging off the
// drawable gets a slot of its own with the probe's offset carried into the
// block's space. The flag picks the short report, not the long one.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/scenery/scenerysectionheader.h"
#include "game/world/scenery/prepared_leaf.h"
#include "game/world/scenery/scenery_view_record.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstring>

namespace nfs::math {
void* eMulVector(void* result, const void* matrix, const void* vector);;
using eMulVectorFn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



namespace nfs::math {
void* NFS_THISCALL UnpackShortRowsToMatrix(const void* self, void* result);
float* NFS_THISCALL ReadTripleWithOne(void* self, float* result);
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math

namespace nfs::sweep02 {
bool GlobalStateBelow2();
}  // namespace nfs::sweep02

namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);
}  // namespace nfs::sweep06

namespace nfs::render {
unsigned Mode_6c13f0();
}  // namespace nfs::render

namespace nfs::world {
}  // namespace nfs::world


namespace nfs::world {

int Measure_729060(void* cone, const float* point, float radius, float* length);
void BuildTransform_73cad0(void* subject, float* matrix, int angle,
                           const void* basisSource);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006BD920 -- bare `ret`, three stack arguments: destination, matrix,
// source. The original hands it the same vector as destination and source,
// which it may because it reads the source out whole before writing.
using TransformFn = void* (void*, const void*, const void*);


void PrepareProbe(void* probe, void* inner, const void* matrix,
                  PreparedSceneryProbe& result) {
    result.record = probe;
    result.sort = At<int>(probe, 0x4);
    // Keep the original float stores before the aliasing vector transform.
    result.carried[0] = At<float>(probe, 0x40) - At<float>(inner, 0x70);
    result.carried[1] = At<float>(probe, 0x44) - At<float>(inner, 0x74);
    result.carried[2] = At<float>(probe, 0x48) - At<float>(inner, 0x78);
    result.carried[3] = 1.0f;
    ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(
        result.carried, matrix, result.carried);
    if (result.sort == 3 || result.sort == 4 || result.sort == 5) {
        const auto* const values = static_cast<const float*>(matrix);
        result.planar[0] = result.carried[0] - values[12];
        result.planar[1] = result.carried[1] - values[13];
        math::NormalisePlanar(result.planar, result.planar);
    }
}

}  // namespace

void PrepareSceneryLeaf(void* self, int leaf, void* listener, int state,
                        PreparedSceneryLeaf& prepared, bool prepareMatrix) {
    prepared.chosen = nullptr;
    prepared.matrixPrepared = false;
    prepared.probeCount = 0;
    auto* const scenery_section_header = static_cast<ScenerySectionHeader*>(self);
    void* const record = scenery_section_header->field_20 + leaf * 64;

    // The listener's own number is a bit index into the set at [self+0x30],
    // the record's group word picking the row of a hundred and twenty-eight
    // bytes. A negative number means the listener keeps no such set.
    const int number = At<int>(listener, 0xc4);
    if (number >= 0) {
        const int group = At<short>(record, 0x1c);
        const unsigned char* const bits = scenery_section_header->field_30;
        if ((bits[(group << 7) + (number >> 3)] &
             (1u << (number & 7))) != 0) {
            return;
        }
    }

    unsigned flags = At<unsigned>(record, 0x18);
    if ((flags & 0x100u) != 0 && !sweep02::GlobalStateBelow2()) {
        return;
    }
    if ((flags & 0x8000000u) != 0 || (flags & 0x40u) != 0) {
        flags |= 0x8000040u;
    }
    if (((flags ^ 0xffffff60u) & At<unsigned>(listener, 0x84) & 0x80000ffu) !=
        0) {
        return;
    }

    void* const instance =
        scenery_section_header->field_18 + At<short>(record, 0x3e) * 72;

    if (state == 1) {
        // The six words of the record's box go through the frame as words --
        // the original copies them rather than pointing at the record -- and
        // the answer replaces the state for everything below.
        unsigned low[3];
        unsigned high[3];
        low[0] = At<unsigned>(record, 0x0);
        low[1] = At<unsigned>(record, 0x4);
        low[2] = At<unsigned>(record, 0x8);
        high[0] = At<unsigned>(record, 0xc);
        high[1] = At<unsigned>(record, 0x10);
        high[2] = At<unsigned>(record, 0x14);
        auto* const view =
            static_cast<::nfs::render::SceneView*>(At<void*>(listener, 0x80));
        state = view->ClassifyBounds(low, high, nullptr);
        if (state == 0) {
            return;
        }
    }

    // The radius the cone is measured with is the instance's own reach lifted
    // by six; the original narrows it on the way into the call, which is what
    // passing it as a float argument does here.
    float length = 0.0f;
    const int measured = Measure_729060(
        listener, &At<float>(record, 0x20),
        At<float>(instance, 0x38) + Global<const float>(NFS_AT(rdata_008B27E0)), &length);
    if (measured <= 1) {
        return;
    }

    const unsigned raw = At<unsigned>(record, 0x18);
    const int score = (raw & 0x2000000u) != 0 ? measured + 10 : measured;

    const unsigned wanted = At<unsigned>(listener, 0x84);
    void* chosen = nullptr;
    if ((wanted & 0x1800u) != 0) {
        if (score < 0x20) {
            return;
        }
        if ((raw & 0x80u) != 0) {
            chosen = At<void*>(instance, 0x30);
        } else if ((raw & 0x1000100u) != 0) {
            chosen = At<void*>(instance, 0x28);
        } else {
            chosen = At<void*>(instance, 0x34);
        }
    } else if ((wanted & 0x20u) != 0) {
        if (score < 0x20) {
            return;
        }
        chosen = At<void*>(instance, 0x30);
    } else if (static_cast<int>(::nfs::render::SceneViewLayout::RequestedCameraMode()) >= 3) {
        if (score < 0x17) {
            return;
        }
        chosen = At<void*>(instance, 0x30);
    } else {
        if (score < 0x12) {
            return;
        }
        // The near drawable is taken outright when the record is far enough
        // out and the score, divided by the holder's own span, has not grown
        // past 8.7. Both tests are the original's way round: the span is
        // floored at six rather than clamped to it, the distance test is
        // `!(length < 25)` so that a distance that is not a number takes the
        // same branch the original gives it, and the ratio test is
        // `!(ratio >= 8.7)` for the same reason -- `test ah,0x1` with `jne`
        // carries "unordered" along with "less".
        bool settled = false;
        void* const holder = At<void*>(instance, 0x28);
        if (holder != nullptr) {
            void* const inner = At<void*>(holder, 0xc);
            if (inner != nullptr && At<short>(inner, 0x14) >= 0x28) {
                const long double floored = Global<const float>(NFS_AT(rdata_008B27E0));
                long double span = At<float>(inner, 0x9c);
                if (span < floored) {
                    span = floored;
                }
                // The original divides before testing length. Keep that
                // operation even on the short-distance path: it sets x87
                // status flags that a conditional division would omit.
                const volatile long double ratio =
                    static_cast<long double>(score) / span;
                if (!(length < Global<const float>(NFS_AT(rdata_008B27E4))) &&
                    !(ratio >= Global<const float>(NFS_AT(rdata_008B27F0)))) {
                    chosen = At<void*>(instance, 0x30);
                    settled = true;
                }
            }
        }
        if (!settled) {
            chosen = render::Mode_6c13f0() == 2u ? At<void*>(instance, 0x28)
                                                  : At<void*>(instance, 0x30);
        }
    }

    if (chosen == nullptr) {
        return;
    }

    prepared.record = record;
    prepared.chosen = chosen;
    prepared.state = state;
    if (prepareMatrix && (At<unsigned>(record, 0x18) & 0x200u) == 0) {
        math::UnpackShortRowsToMatrix(record, prepared.matrix);
        math::ReadTripleWithOne(record, prepared.matrix + 12);
        if (((At<unsigned>(record, 0x18) & At<unsigned>(listener, 0x84)) &
             0x100u) != 0) {
            prepared.matrix[14] = Global<const float>(NFS_AT(data_00902148)) +
                                  prepared.matrix[14];
        }
        if ((At<unsigned>(listener, 0x84) & 0x800u) != 0) {
            prepared.matrix[10] = -prepared.matrix[10];
        }
        prepared.matrixPrepared = true;
        void* const frustum = At<void*>(listener, 0x80);
        void* const inner = At<void*>(chosen, 0xc);
        // BuildTransform_73cad0 writes the shared billboard axis. Its matrix
        // and all dependent probe arithmetic remain on the ordered replay.
        const bool billboard = (At<unsigned>(listener, 0x84) & 0x4000u) != 0 &&
            inner != nullptr && (At<unsigned char>(inner, 0xe) & 0x80u) != 0;
        if (!billboard && inner != nullptr &&
            (frustum == reinterpret_cast<void*>(NFS_AT(bss_00919650)) ||
             frustum == reinterpret_cast<void*>(NFS_AT(bss_009196C0)))) {
            prepared.probeInner = inner;
            void* probe = file::ChunkModelReference::NextRecord(chosen, nullptr);
            while (probe != nullptr && prepared.probeCount < 4) {
                PrepareProbe(probe, inner, prepared.matrix,
                             prepared.probes[prepared.probeCount++]);
                probe = file::ChunkModelReference::NextRecord(chosen, probe);
            }
        }
    }
}

void PublishSceneryLeaf(const PreparedSceneryLeaf& prepared, void* listener) {
    void* const chosen = prepared.chosen;
    if (chosen == nullptr) return;
    void* const record = prepared.record;
    const int state = prepared.state;

    // The plain report: three words into the listener's list and nothing else.
    //
    // The flag picks this path, and its absence picks the long one -- which is
    // the way round `test ah,0x2; je 0x72938f` at 0x00729352 has it: `je`
    // fires when the bit is CLEAR and lands on `push 0x1; call 0x405ed0`, the
    // block from the bump allocator. Written the other way round, every record
    // without the flag got a zero where the drawer expects the block holding
    // its matrix, and nothing of the world was drawn but what a collision had
    // already turned dynamic.
    if ((At<unsigned>(record, 0x18) & 0x200u) != 0) {
        const unsigned cursor = At<unsigned>(listener, 0x8c);
        if (cursor >= At<unsigned>(listener, 0x90)) {
            return;
        }
        At<unsigned>(listener, 0x8c) = cursor + sizeof(SceneryBucketItem);
        auto* const entry = reinterpret_cast<SceneryBucketItem*>(cursor);
        entry->taggedModel =
            reinterpret_cast<unsigned>(chosen) + static_cast<unsigned>(state);
        entry->transform = nullptr;
        entry->descriptor = record;
        return;
    }

    void* const block = ::nfs::render::FrameArena::AllocateMatrices(1u);
    if (block == nullptr) {
        return;
    }
    if (prepared.matrixPrepared) {
        std::memcpy(block, prepared.matrix, sizeof(prepared.matrix));
    } else {
        // Preserve allocation-before-unpack on the original serial path.
        math::UnpackShortRowsToMatrix(record, block);
        math::ReadTripleWithOne(record, &At<float>(block, 0x30));
        if (((At<unsigned>(record, 0x18) & At<unsigned>(listener, 0x84)) &
             0x100u) != 0) {
            At<float>(block, 0x38) =
                Global<const float>(NFS_AT(data_00902148)) + At<float>(block, 0x38);
        }
        if ((At<unsigned>(listener, 0x84) & 0x800u) != 0) {
            At<float>(block, 0x28) = -At<float>(block, 0x28);
        }
    }

    const unsigned cursor = At<unsigned>(listener, 0x8c);
    if (cursor >= At<unsigned>(listener, 0x90)) {
        return;
    }
    At<unsigned>(listener, 0x8c) = cursor + sizeof(SceneryBucketItem);
    auto* const entry = reinterpret_cast<SceneryBucketItem*>(cursor);
    entry->taggedModel =
        reinterpret_cast<unsigned>(chosen) + static_cast<unsigned>(state);

    if ((At<unsigned>(listener, 0x84) & 0x4000u) != 0) {
        void* const inner = At<void*>(chosen, 0xc);
        if (inner != nullptr && (At<unsigned char>(inner, 0xe) & 0x80u) != 0) {
            // The turn is the block's own heading in sixtieths, taken through
            // the CRT's truncation and folded onto a full circle. `cdq` in the
            // original throws the high half of that answer away before the
            // division, so the fold is a thirty-two bit one.
            alignas(16) float matrix[16];
            const int turn =
                ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(
                                       At<float>(block, 0x30)) *
                                   Global<const float>(NFS_AT(rdata_008B27B8))) %
                360;
            BuildTransform_73cad0(At<void*>(listener, 0x80), matrix, turn,
                                  block);
            sweep06::Shuffle_45ecf0(block, block, matrix);
        }
    }

    entry->transform = block;
    entry->descriptor = record;

    // Only the two named frustums walk the probes; everything else is done.
    void* const frustum = At<void*>(listener, 0x80);
    if (frustum != reinterpret_cast<void*>(NFS_AT(bss_00919650)) &&
        frustum != reinterpret_cast<void*>(NFS_AT(bss_009196C0))) {
        return;
    }

    unsigned probeIndex = 0;
    void* probe = file::ChunkModelReference::NextRecord(chosen, nullptr);
    while (probe != nullptr) {
        void* const inner = At<void*>(chosen, 0xc);
        if (inner != nullptr) {
            const unsigned kind =
                At<void*>(listener, 0x80) !=
                        reinterpret_cast<void*>(NFS_AT(bss_00919650))
                    ? 2u
                    : 1u;
            void* const slot = render::PooledFlareRenderer::TakeSlot(kind);
            if (slot != nullptr) {
                float carried[4];
                const auto* const cached = probeIndex < prepared.probeCount &&
                    prepared.probeInner == inner &&
                    prepared.probes[probeIndex].record == probe &&
                    prepared.probes[probeIndex].sort == At<int>(probe, 0x4)
                    ? &prepared.probes[probeIndex] : nullptr;
                if (cached != nullptr) {
                    std::memcpy(carried, cached->carried, sizeof(carried));
                } else {
                    carried[0] = At<float>(probe, 0x40) - At<float>(inner, 0x70);
                    carried[1] = At<float>(probe, 0x44) - At<float>(inner, 0x74);
                    carried[2] = At<float>(probe, 0x48) - At<float>(inner, 0x78);
                    carried[3] = 1.0f;
                    ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(
                        carried, entry->transform, carried);
                }

                // The slot keeps its last position, and a position that has
                // moved at all resets the slot's own measure to 999. The
                // comparison is the original's `fucompp` with `test ah,0x44`:
                // the write is skipped only when all three are exactly equal,
                // so a value that is not a number resets it too.
                void* const owner = At<void*>(At<void*>(listener, 0x80), 0x68);
                if (owner != nullptr &&
                    At<float>(owner, 0x36a0) >
                        Global<const float>(NFS_AT(sharedFloatZero))) {
                    if (!(At<float>(slot, 0x10) == carried[0] &&
                          At<float>(slot, 0x14) == carried[1] &&
                          At<float>(slot, 0x18) == carried[2])) {
                        At<float>(slot, 0x1c) = 999.0f;
                    }
                }

                // Written as words where the comparison above reads them as
                // floats, and the loop puts the read after the write on the
                // next turn.
                ::nfs::StoreWord(slot, 0x10u, carried[0]);
                ::nfs::StoreWord(slot, 0x14u, carried[1]);
                ::nfs::StoreWord(slot, 0x18u, carried[2]);

                const int sort = At<int>(probe, 0x4);
                At<unsigned char>(slot, 0x2c) =
                    static_cast<unsigned char>(sort + 0xe);
                if (sort == 3 || sort == 4 || sort == 5) {
                    At<unsigned char>(slot, 0x2d) = 4;
                    void* const carriedBlock = entry->transform;
                    float planar[2];
                    if (cached != nullptr) {
                        std::memcpy(planar, cached->planar, sizeof(planar));
                    } else {
                        planar[0] =
                            carried[0] - At<float>(carriedBlock, 0x30);
                        planar[1] =
                            carried[1] - At<float>(carriedBlock, 0x34);
                        math::NormalisePlanar(planar, planar);
                    }
                    ::nfs::StoreWord(slot, 0x20u, planar[0]);
                    ::nfs::StoreWord(slot, 0x24u, planar[1]);
                    At<unsigned>(slot, 0x28) = 0u;
                } else {
                    At<unsigned char>(slot, 0x2d) = 2;
                }
            }
        }
        ++probeIndex;
        probe = file::ChunkModelReference::NextRecord(chosen, probe);
    }
}

void NFS_THISCALL ScenerySectionHeader_DrawAScenery(void* self, int leaf,
                                                  void* listener, int state) {
    PreparedSceneryLeaf prepared;
    PrepareSceneryLeaf(self, leaf, listener, state, prepared, false);
    PublishSceneryLeaf(prepared, listener);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00729120, nfs::world::ScenerySectionHeader_DrawAScenery);
NFS_DIAGNOSTIC_CODE(0x00729120, nfs::world::ScenerySectionHeader_DrawAScenery);
