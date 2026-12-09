#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/camera/movers/nis_camera_mover.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/camera/controllers/camera_motion_projection.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "game/camera/controllers/camera_track_node.h"
#include "game/camera/controllers/camera_cut_track.h"
#include "game/camera/controllers/camera_overlay.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
using InvertRigidTransform_6bde60Fn = void*(void* result, const void* source);
}  // namespace nfs::camera
namespace nfs::math {
void* Identity_4450c0(void* matrix);
using Identity_4450c0Fn = void*(void* matrix);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void NFS_THISCALL Clear_469210(void* self);
}  // namespace nfs::camera
namespace nfs::math {
void NFS_STDCALL ClearPairWithFlags(void* record);
void NFS_THISCALL PrepareThreeStepBlocks(void* self);
void NFS_THISCALL PublishViewportMetrics(void* self, void* target);
}  // namespace nfs::math
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str


// Loading an ICE cut into a camera mover, zCamera.obj.

namespace nfs::camera {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}

// A word read as raw bits, for fields the code around reads as floats.
unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The body of 0x00472340, which the original expands inline for every
// channel but the first two: the start value and slope are kept at +0x1C
// and +0x18 as raw words, and the two cubic coefficients at +0x10 and
// +0x14 are formed from the span end - start, wide, with 3.0 read from
// [0x008945EC].
// The two native sums differ in operand order (roll/focus versus the other
// scalar channels). Keep the x87 span wide and round only the two coefficients.
template<bool SlopeFirst = false> void Coefficients(void* channel) {
    if constexpr (SlopeFirst) {
        asm volatile(
            "flds 8(%[p])\n\tfsubs (%[p])\n\t"
            "movl 4(%[p]),%%eax\n\tmovl (%[p]),%%edx\n\t"
            "flds 4(%[p])\n\tmovl %%eax,24(%[p])\n\t"
            "fadds 12(%[p])\n\tmovl %%edx,28(%[p])\n\t"
            "fld %%st(1)\n\tfadd %%st(0),%%st(0)\n\t"
            "fsubrp %%st,%%st(1)\n\tfstps 16(%[p])\n\t"
            "fmuls %[three]\n\tfsubs 12(%[p])\n\tflds 4(%[p])\n\t"
            "fadd %%st(0),%%st(0)\n\tfsubrp %%st,%%st(1)\n\tfstps 20(%[p])"
            : : [p] "r"(channel), [three] "m"(NFS_OBJ(rdata_008945E6, .field_06))
            : "eax", "edx", "st", "st(1)", "st(2)", "memory");
    } else {
        asm volatile(
            "flds 8(%[p])\n\tfsubs (%[p])\n\t"
            "movl 4(%[p]),%%eax\n\tmovl (%[p]),%%edx\n\t"
            "flds 12(%[p])\n\tmovl %%eax,24(%[p])\n\t"
            "fadds 4(%[p])\n\tmovl %%edx,28(%[p])\n\t"
            "fld %%st(1)\n\tfadd %%st(0),%%st(0)\n\t"
            "fsubrp %%st,%%st(1)\n\tfstps 16(%[p])\n\t"
            "fmuls %[three]\n\tfsubs 12(%[p])\n\tflds 4(%[p])\n\t"
            "fadd %%st(0),%%st(0)\n\tfsubrp %%st,%%st(1)\n\tfstps 20(%[p])"
            : : [p] "r"(channel), [three] "m"(NFS_OBJ(rdata_008945E6, .field_06))
            : "eax", "edx", "st", "st(1)", "st(2)", "memory");
    }
}

long double LoadEndpoint(const volatile float& source) {
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(source) : "memory");
    return value;
}
long double LoadEndpoint(const volatile unsigned char& source) { return source; }

void SnapshotPoint(float* destination, const void* source) {
    asm volatile(
        "flds 4(%[s])\n\tflds 8(%[s])\n\tmovl (%[s]),%%eax\n\t"
        "movl %%eax,(%[d])\n\tfxch %%st(1)\n\tfstps 4(%[d])\n\tfstps 8(%[d])"
        : : [s] "r"(source), [d] "r"(destination) : "eax", "st", "st(1)", "memory");
}

// Start and end of a channel set from two floats; either differing from
// the other end's old value raises the dirty half word +0x28 to 2
// (0x44/jnp: unordered raises it too).
template<bool SlopeFirst, class Source>
void SetEnds(NISScalarChannel* volatile& receiver,
             const volatile Source& firstSource, const volatile Source& secondSource) {
    const long double first = LoadEndpoint(firstSource);
    void* channel = receiver;
    At<float>(channel, 0) = static_cast<float>(first);
    if (first != At<float>(channel, 8)) At<unsigned short>(channel, 0x28) = 2;
    const long double second = LoadEndpoint(secondSource);
    channel = receiver;
    At<float>(channel, 8) = static_cast<float>(second);
    if (second != At<float>(channel, 0)) At<unsigned short>(channel, 0x28) = 2;
    Coefficients<SlopeFirst>(receiver);
}

}  // namespace

using FormatCutName = int(char* buffer, const char* format, ...);
using SetWorldCutName = void NFS_THISCALL(void* world, const char* name);
using PublishVectorWords = void NFS_THISCALL(void* trio, unsigned x,
                                           unsigned y, unsigned z);
using ReadAngleWord = int(unsigned value, unsigned scale);
using ReadAngleDeltaWords = long double(unsigned first, unsigned second);
using ComposeCutFrame = void(void* result, const void* rows,
                                 const void* translation);
using ClearCutFrame = void NFS_THISCALL(void* matrix);
using ReadCameraView = void* NFS_THISCALL(void* object);
using ResetCutPair = void NFS_STDCALL(void* channel);
using PublishAnglePair = void NFS_THISCALL(void* self, void* channel);
using ReadCutProgress = long double NFS_THISCALL(void* track);
using PublishScalarWord = void NFS_THISCALL(void* channel, unsigned value);
using SolveVectorChannels = void NFS_THISCALL(void* trio);

struct NISCameraMover::CutTransition {
    void* previous;
    void* track;
    void* before;
    void* next;
    bool changed;
    bool restart;
};

bool NISCameraMover::SelectCut(CutTransition& state, const volatile unsigned& actualForce) {
    void* const track = NFS_OBJ(iceManagerStorage, .field_24);
    state.previous = cut;
    state.track = track;

    // 0x00482160..0x004821A7: the cut for now, none without a track.
    void* cut = nullptr;
    if (track != nullptr) {
        cut = FindSpanAt_47b150(track, const_cast<float*>(&spanStart), const_cast<float*>(&spanEnd), nullptr);
    }

    // 0x004821A7..0x0048222F: did the cut change, and does a sequence
    // start or end here.
    void* const before = this->cut;
    const unsigned char force = *reinterpret_cast<const volatile unsigned char*>(&actualForce);
    const bool changed = before != cut;
    bool restart = false;
    if (changed) {
        if (cut != nullptr && before != nullptr &&
            !::nfs::camera::CameraTrackSidesJoined(before, 1u, cut,
                                                            0u)) {
            restart = true;
        }
    } else if (force == 0) {
        return false;
    }
    if (cut != nullptr && before == nullptr &&
        (At<unsigned char>(cut, 0x1) & 1) == 0) {
        restart = true;
    }
    if (before != nullptr && cut == nullptr &&
        (At<unsigned char>(before, 0x1) & 1) == 0) {
        restart = true;
    }
    this->cut = cut;

    state.before = before;
    state.next = cut;
    state.changed = changed;
    state.restart = restart;
    return true;
}

bool NISCameraMover::SnapshotCutTransition(CutTransition& state) {
    const bool restart = state.restart;
    const bool changed = state.changed;
    void* const track = state.track;
    void* const cut = state.next;
    // 0x00482237..0x00482280: snapshot of the two vectors at [+0x80].
    if (restart) {
        render::AccumulationBuffer::RequestFlush();
        SnapshotPoint(cachedPosition, carFrame);
        void* const axisFrame = carFrame;
        SnapshotPoint(cachedAxis, reinterpret_cast<void*>(reinterpret_cast<unsigned>(axisFrame) + 0x10u));
    }

    // 0x00482286..0x004822E8: announce the new cut.
    if (changed) {
        int number = 0;
        if (track != nullptr) {
            const float middle = static_cast<float>(
                (static_cast<long double>(this->spanEnd) +
                 this->spanStart) *
                NFS_OBJ(cameraCurveHalfRecord, .half));
            number = static_cast<CameraCutTrack*>(track)->FindSegment(middle);
        }
        void* const world = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (world != nullptr) {
            char name[0x40];
            ::nfs::Named<FormatCutName>(&::nfs::str::Format)(
                name, reinterpret_cast<const char*>(NFS_AT(rdata_00894FD4)), number);
            Slot<SetWorldCutName>(world, 0x58)(world, name);
        }
    }
    if (cut == nullptr) {
        return false;
    }

    return true;
}

void NISCameraMover::LoadCutChannels(CutTransition& state) {
    void* const cut = state.next;
    void* const track = state.track;
    this->eyeMode = At<unsigned char>(cut, 0x4);
    this->aimMode = At<unsigned char>(cut, 0x5);

    // 0x00482306..0x0048237F: four pairs of vectors cleared.
    unsigned eye[2][4];
    unsigned look[2][4];
    unsigned firstSample[2][4];
    unsigned secondSample[2][4];
    ::nfs::FillWords(eye, 0u, 8u);
    ::nfs::FillWords(look, 0u, 8u);
    ::nfs::FillWords(firstSample, 0u, 8u);
    ::nfs::FillWords(secondSample, 0u, 8u);

    ReadCameraTrackEye(static_cast<CameraTrackNode*>(cut), 0u, eye[0]);
    ReadCameraTrackEye(static_cast<CameraTrackNode*>(cut), 1u, eye[1]);
    ReadCameraTrackLook(static_cast<CameraTrackNode*>(cut), 0u, look[0]);
    ReadCameraTrackLook(static_cast<CameraTrackNode*>(cut), 1u, look[1]);

    // Written by 0x0047F490 as floats, moved on as raw words.
    unsigned startSide;
    unsigned endSide;
    unsigned startAngle;
    unsigned endAngle;
    SampleCameraTrackSide(
        reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), firstSample[0], secondSample[0],
        &startSide, &startAngle, static_cast<CameraTrackNode*>(cut), 0u, track);
    SampleCameraTrackSide(
        reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), firstSample[1], secondSample[1],
        &endSide, &endAngle, static_cast<CameraTrackNode*>(cut), 1u, track);

    // 0x00482410..0x00482503: the eye and look trios.
    ::nfs::CodeAt<PublishVectorWords>(0x0046a3c0u)(
        this->eyeChannel, eye[0][0], eye[0][1], eye[0][2]);
    ::nfs::CodeAt<PublishVectorWords>(0x0046a420u)(
        this->eyeChannel, firstSample[0][0], firstSample[0][1],
        firstSample[0][2]);
    ::nfs::CodeAt<PublishVectorWords>(0x0046a480u)(
        this->eyeChannel, eye[1][0], eye[1][1], eye[1][2]);
    {
        void* const trio = this->eyeChannel;
        ::nfs::StoreWord<unsigned>(trio, 0xc, firstSample[1][0]);
        ::nfs::StoreWord<unsigned>(trio, 0x38, firstSample[1][1]);
        ::nfs::StoreWord<unsigned>(trio, 0x64, firstSample[1][2]);
    }
    ::nfs::CodeAt<PublishVectorWords>(0x0046a3c0u)(
        this->aimChannel, look[0][0], look[0][1], look[0][2]);
    ::nfs::CodeAt<PublishVectorWords>(0x0046a420u)(
        this->aimChannel, secondSample[0][0], secondSample[0][1],
        secondSample[0][2]);
    ::nfs::CodeAt<PublishVectorWords>(0x0046a480u)(
        this->aimChannel, look[1][0], look[1][1], look[1][2]);
    {
        void* const trio = this->aimChannel;
        ::nfs::StoreWord<unsigned>(trio, 0xc, secondSample[1][0]);
        ::nfs::StoreWord<unsigned>(trio, 0x38, secondSample[1][1]);
        ::nfs::StoreWord<unsigned>(trio, 0x64, secondSample[1][2]);
    }

    // 0x00482506..0x00482570: the channel at +0x8C, from the cut's floats
    // +0x4C/+0x50 and the two side samples.
    {
        const long double start = LoadEndpoint(At<float>(cut, 0x4c));
        void* channel = this->rollChannel;
        At<float>(channel, 0x0) = static_cast<float>(start);
        if (start != At<float>(channel, 0x8)) {
            At<unsigned short>(channel, 0x28) = 2;
        }
        channel = this->rollChannel;
        const long double oldSlope = LoadEndpoint(At<float>(channel, 0xc));
        ::nfs::StoreWord<unsigned>(channel, 0x4, startSide);
        if (__builtin_bit_cast(float, startSide) != oldSlope) {
            At<unsigned short>(channel, 0x28) = 2;
        }
        const long double end = LoadEndpoint(At<float>(cut, 0x50));
        channel = this->rollChannel;
        At<float>(channel, 0x8) = static_cast<float>(end);
        if (end != At<float>(channel, 0x0)) {
            At<unsigned short>(channel, 0x28) = 2;
        }
        ::nfs::StoreWord<unsigned>(this->rollChannel, 0xc, endSide);
    }

    // 0x00482573..0x00482636: the channel at +0x90, angles of the cut's
    // floats +0x54/+0x58 (0x417F5C2A is the scale 0x0046D620 uses too).
    {
        const unsigned startWord = LoadWord(cut, 0x54);
        const int startTurn =
            ::nfs::CodeAt<ReadAngleWord>(0x0045ded0u)(startWord,
                                                          0x417f5c2au);
        const float startValue = static_cast<float>(static_cast<int>(
            static_cast<unsigned short>(
                static_cast<unsigned>(startTurn) << 1)));
        void* channel = this->unk_90;
        At<float>(channel, 0x0) = startValue;
        if (startValue != At<float>(channel, 0x8)) {
            At<unsigned short>(channel, 0x28) = 2;
        }
        const long double startDelta =
            ::nfs::CodeAt<ReadAngleDeltaWords>(0x0046d620u)(LoadWord(cut, 0x54),
                                                          startAngle);
        channel = this->unk_90;
        At<float>(channel, 0x4) = static_cast<float>(startDelta);
        if (startDelta != At<float>(channel, 0xc)) {
            At<unsigned short>(channel, 0x28) = 2;
        }

        const unsigned endWord = LoadWord(cut, 0x58);
        const int endTurn =
            ::nfs::CodeAt<ReadAngleWord>(0x0045ded0u)(endWord,
                                                          0x417f5c2au);
        const float endValue = static_cast<float>(static_cast<int>(
            static_cast<unsigned short>(static_cast<unsigned>(endTurn) << 1)));
        channel = this->unk_90;
        At<float>(channel, 0x8) = endValue;
        if (endValue != At<float>(channel, 0x0)) {
            At<unsigned short>(channel, 0x28) = 2;
        }
        const long double endDelta =
            ::nfs::CodeAt<ReadAngleDeltaWords>(0x0046d620u)(LoadWord(cut, 0x58),
                                                          endAngle);
        At<float>(this->unk_90, 0xc) = static_cast<float>(endDelta);
    }

}

void NISCameraMover::RebaseCutChannels(CutTransition& state) {
    auto* const self = this;
    void* const cut = state.next;
    const bool restart = state.restart;
    const bool changed = state.changed;
    // 0x00482639..0x0048265A: a sequence start re-bases +0xD0.
    if (restart) {
        void* const base = cachedFrame;
        ::nfs::Named<::nfs::math::Identity_4450c0Fn>(&::nfs::math::Identity_4450c0)(base);
        unsigned char* const source =
            static_cast<unsigned char*>(this->carFrame);
        ::nfs::CodeAt<ComposeCutFrame>(0x00466a60u)(base, source + 0x10,
                                                        source);
    }

    // 0x00482662..0x00482A96: ends re-based into the cut's spaces.
    if (changed) {
        NFS_OBJ(iceManagerStorage, .field_72) =
            static_cast<unsigned char>((At<unsigned char>(cut, 0x1) >> 1) & 1);
    }
    if (changed && (At<unsigned char>(cut, 0x1) & 1) != 0) {
        alignas(16) unsigned composed[16];
        alignas(16) unsigned sourceSpace[16];
        alignas(16) unsigned baseSpace[16];
        alignas(16) unsigned viewSpace[16];
        unsigned eyeTrio[0x22];
        unsigned lookTrio[0x22];
        unsigned sideChannel[12];
        unsigned angleChannel[15];

        ::nfs::Named<ClearCutFrame>(&::nfs::camera::Clear_469210)(composed);
        ::nfs::Named<ClearCutFrame>(&::nfs::camera::Clear_469210)(sourceSpace);
        unsigned char* const source =
            static_cast<unsigned char*>(this->carFrame);
        ::nfs::CodeAt<ComposeCutFrame>(0x00466a60u)(composed,
                                                        source + 0x10, source);
        ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60)(sourceSpace, composed);
        ::nfs::Named<ClearCutFrame>(&::nfs::camera::Clear_469210)(baseSpace);
        ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60)(
            baseSpace, cachedFrame);
        InitializeUniformCameraMotionCurves(
            reinterpret_cast<CameraMotionCurves3*>(eyeTrio), 1u, 0x3f800000u);
        InitializeUniformCameraMotionCurves(
            reinterpret_cast<CameraMotionCurves3*>(lookTrio), 1u, 0x3f800000u);

        // 0x0048271A..0x004827AB: two channels, zero with scale 1.0 and
        // the half words 0 and 1 at +0x28/+0x2A.
        ::nfs::FillWords(sideChannel, 0u, 9u);
        sideChannel[9] = 0x3f800000u;
        sideChannel[10] = 0x00010000u;
        ::nfs::FillWords(angleChannel, 0u, 9u);
        angleChannel[9] = 0x3f800000u;
        angleChannel[10] = 0x00010000u;
        ::nfs::Named<ClearCutFrame>(&::nfs::camera::Clear_469210)(viewSpace);

        // 0x004827B4..0x004827F7: the world's view, for kind 3.
        void* view = nullptr;
        if (this->eyeMode == 3 || this->aimMode == 3) {
            void* const world = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            if (world != nullptr) {
                void* const camera = Slot<ReadCameraView>(world, 0x48)(world);
                if (camera != nullptr) {
                    view = viewSpace;
                    ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60)(
                        viewSpace,
                        Slot<ReadCameraView>(camera, 0x30)(camera));
                }
            }
        }

        // 0x004827FA..0x0048284E: the space of each end by its kind.
        const int eyeKind = this->eyeMode;
        void* eyeSpace = nullptr;
        if (eyeKind == 0) {
            eyeSpace = sourceSpace;
        } else if (eyeKind == 2) {
            eyeSpace = baseSpace;
        } else if (eyeKind == 3) {
            eyeSpace = view;
        }
        const int lookKind = this->aimMode;
        void* lookSpace = nullptr;
        if (lookKind == 0) {
            lookSpace = sourceSpace;
        } else if (lookKind == 2) {
            lookSpace = baseSpace;
        } else if (lookKind == 3) {
            lookSpace = view;
        }

        void* const eyeOrigin =
            eyeKind == 0
                ? static_cast<unsigned char*>(this->carFrame) + 0x50
                : nullptr;
        ProjectCameraEyeMotion(reinterpret_cast<CameraMover*>(self),
            reinterpret_cast<CameraMotionCurves3*>(eyeTrio), eyeSpace,
            static_cast<const float*>(eyeOrigin));
        void* const lookOrigin =
            this->aimMode == 0
                ? static_cast<unsigned char*>(this->carFrame) + 0x50
                : nullptr;
        ProjectCameraLookMotion(reinterpret_cast<CameraMover*>(self),
            reinterpret_cast<CameraMotionCurves3*>(lookTrio), lookSpace,
            static_cast<const float*>(lookOrigin));
        ::nfs::Named<ResetCutPair>(&::nfs::math::ClearPairWithFlags)(sideChannel);
        ::nfs::Named<PublishAnglePair>(&::nfs::math::PublishViewportMetrics)(self, angleChannel);

        // 0x004828B0..0x004828F7: which span end is the time nearer to;
        // the second distance starts from the time rounded to float.
        const long double now = ::nfs::Named<ReadCutProgress>(&::nfs::camera::Progress_47b3a0)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)));
        volatile float nowRounded = static_cast<float>(now);
        long double fromStart = now - this->spanStart;
        if (fromStart < NFS_OBJ(sharedFloatZero)) {
            fromStart = -fromStart;
        }
        long double fromEnd =
            static_cast<long double>(nowRounded) - this->spanEnd;
        if (fromEnd < NFS_OBJ(sharedFloatZero)) {
            fromEnd = -fromEnd;
        }

        if (fromStart < fromEnd) {
            // 0x004828FD..0x004829C9: nearer the start, set the starts.
            ::nfs::CodeAt<PublishVectorWords>(0x0046a3c0u)(
                this->eyeChannel, eyeTrio[0x0], eyeTrio[0xb],
                eyeTrio[0x16]);
            ::nfs::CodeAt<PublishVectorWords>(0x0046a420u)(
                this->eyeChannel, eyeTrio[0x1], eyeTrio[0xc],
                eyeTrio[0x17]);
            ::nfs::CodeAt<PublishVectorWords>(0x0046a3c0u)(
                this->aimChannel, lookTrio[0x0], lookTrio[0xb],
                lookTrio[0x16]);
            ::nfs::CodeAt<PublishVectorWords>(0x0046a420u)(
                this->aimChannel, lookTrio[0x1], lookTrio[0xc],
                lookTrio[0x17]);
            PublishCameraMotionCurrent(reinterpret_cast<CameraMotionCurve*>(rollChannel),
                                                        sideChannel[0]);
            ::nfs::CodeAt<PublishScalarWord>(0x0046a170u)(this->rollChannel,
                                                        sideChannel[1]);
            PublishCameraMotionCurrent(reinterpret_cast<CameraMotionCurve*>(unk_90),
                                                        angleChannel[0]);
            ::nfs::CodeAt<PublishScalarWord>(0x0046a170u)(this->unk_90,
                                                        angleChannel[1]);
        } else {
            // 0x004829CE..0x00482A93: otherwise the ends.
            ::nfs::CodeAt<PublishVectorWords>(0x0046a480u)(
                this->eyeChannel, eyeTrio[0x0], eyeTrio[0xb],
                eyeTrio[0x16]);
            {
                void* const trio = this->eyeChannel;
                ::nfs::StoreWord<unsigned>(trio, 0xc, eyeTrio[0x1]);
                ::nfs::StoreWord<unsigned>(trio, 0x38, eyeTrio[0xc]);
                ::nfs::StoreWord<unsigned>(trio, 0x64, eyeTrio[0x17]);
            }
            ::nfs::CodeAt<PublishVectorWords>(0x0046a480u)(
                this->aimChannel, lookTrio[0x0], lookTrio[0xb],
                lookTrio[0x16]);
            {
                void* const trio = this->aimChannel;
                ::nfs::StoreWord<unsigned>(trio, 0xc, lookTrio[0x1]);
                ::nfs::StoreWord<unsigned>(trio, 0x38, lookTrio[0xc]);
                ::nfs::StoreWord<unsigned>(trio, 0x64, lookTrio[0x17]);
            }
            PublishCameraMotionTarget(reinterpret_cast<CameraMotionCurve*>(rollChannel),
                                                        sideChannel[0]);
            ::nfs::StoreWord<unsigned>(this->rollChannel, 0xc,
                                       sideChannel[1]);
            PublishCameraMotionTarget(reinterpret_cast<CameraMotionCurve*>(unk_90),
                                                        angleChannel[0]);
            ::nfs::StoreWord<unsigned>(this->unk_90, 0xc,
                                       angleChannel[1]);
        }
    }

}

void NISCameraMover::SolveCutChannels(CutTransition& state) {
    void* const cut = state.next;
    // 0x00482A9B..0x00482E78: coefficients of every channel.
    ::nfs::Named<SolveVectorChannels>(&::nfs::math::PrepareThreeStepBlocks)(this->eyeChannel);
    ::nfs::Named<SolveVectorChannels>(&::nfs::math::PrepareThreeStepBlocks)(this->aimChannel);
    Coefficients(this->rollChannel);
    Coefficients(this->unk_90);
    SetEnds<true>(lensChannel, At<float>(cut, 0x5c), At<float>(cut, 0x60));
    SetEnds<true>(shakeAmplitude, At<float>(cut, 0x64), At<float>(cut, 0x68));
    SetEnds<true>(shakeFrequency, At<float>(cut, 0x6c), At<float>(cut, 0x70));
    SetEnds<false>(focusChannel, At<float>(cut, 0x74), At<float>(cut, 0x78));
    SetEnds<true>(apertureChannel, At<unsigned char>(cut, 0x7c),
            At<unsigned char>(cut, 0x7d));
    SetEnds<true>(depthChannel, At<unsigned char>(cut, 0x7e),
            At<unsigned char>(cut, 0x7f));
    SetEnds<true>(scaleChannel, At<unsigned char>(cut, 0x80),
            At<unsigned char>(cut, 0x81));

}

void NISCameraMover::UpdateCutOverlay(CutTransition& state) {
    void* const previous = state.previous;
    void* const cut = state.next;
    // 0x00482E7B..0x00482EB1: the overlay of a new cut.
    const int mode = NFS_OBJ(iceManagerStorage, .field_28);
    if (mode == 0 || mode == 5 || mode == 7) {
        if (previous == nullptr ||
            At<unsigned char>(previous, 0xa) != At<unsigned char>(cut, 0xa)) {
            CameraOverlay::Hide();
            CameraOverlay::Show(
                At<unsigned char>(cut, 0xa));
        }
    }
}

void NISCameraMover::PrepareCut(const volatile unsigned& actualForce) {
    CutTransition transition;
    if (!SelectCut(transition, actualForce)) return;
    if (!SnapshotCutTransition(transition)) return;
    LoadCutChannels(transition);
    RebaseCutChannels(transition);
    SolveCutChannels(transition);
    UpdateCutOverlay(transition);
}

namespace {
__attribute__((noipa)) void PrepareIncomingCut(NISCameraMover* self, const volatile unsigned* force) {
    self->PrepareCut(*force);
}
}
// The first word is unread. The force byte is borrowed until after FindSpan.
__attribute__((naked,noipa)) void NFS_THISCALL PrepareNISCameraCut(
    [[maybe_unused]] NISCameraMover*, [[maybe_unused]] unsigned, [[maybe_unused]] unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 12(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[prepare]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8"
        : : [prepare] "i"(&PrepareIncomingCut) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00482160, nfs::camera::PrepareNISCameraCut);
NFS_DIAGNOSTIC_CODE(0x00482160, nfs::camera::PrepareNISCameraCut);
