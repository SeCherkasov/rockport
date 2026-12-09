#include "game/world/scenery/visible_section_directory.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/world/streaming/track_streaming_prediction.h"
#include "game/world/streaming/track_streaming_parameters.h"
#include "game/world/streaming/track_streaming_zone.h"

#include "core/field.h"
#include "core/hook.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamersection.h"

namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*);
namespace {

unsigned RawWord(const void* source, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<const unsigned char*>(source) + offset, 4);
    return word;
}
void PublishWord(void* destination, unsigned offset, unsigned word) {
    ::nfs::StoreWord(destination, offset, word);
    // An original argument cell can overlap the destination record.
    __asm__ volatile("" ::: "memory");
}
struct __attribute__((may_alias)) SectionPriorityView {
    unsigned char unk_00[0x28];
    float position[2];
    unsigned char unk_30[0x28];
    void* scenery;
};
static_assert(offsetof(SectionPriorityView, position) == 0x28);
static_assert(offsetof(SectionPriorityView, scenery) == 0x58);
struct __attribute__((may_alias)) ZoneLabel {
    unsigned char unk_00[0x0c];
    short identifier;
};

const void* NextZone(void*,const float* position,const void* previous) {
    return TrackPathManager_FindZone(&TrackPathManager::Get(),position,6,const_cast<void*>(previous));
}
bool ZoneAtPoint(void*,const float* position,short* identifier) {
    auto* label=static_cast<ZoneLabel*>(FindVisibleSectionRegion(&VisibleSectionManager::Shared(),position));
    if(!label)return false;
    *identifier=label->identifier;
    return true;
}
float ZoneSpeedLimit(void*) {return TrackStreamingParameters::Current().motionSpeedLimit;}
int ZoneBarrierCount(void* context) {return static_cast<TrackStreamer*>(context)->field_14;}
const float* ZoneBarriers(void* context) {return reinterpret_cast<const float*>(static_cast<TrackStreamer*>(context)->field_18);}

__attribute__((noipa)) void PublishIncoming(TrackStreamer* streamer,
                                           volatile TrackMotionArguments* incoming) {
    TrackStreamingPrediction(*streamer).Publish(*incoming);
}
} // namespace

void TrackStreamingPrediction::Publish(volatile TrackMotionArguments& incoming) {
    const unsigned index = incoming.index;
    auto* slot = reinterpret_cast<unsigned char*>(&streamer_) + index * 0x64u + 0xc0u;
    const void* position = incoming.position;
    PublishWord(slot, 0, RawWord(position, 0));
    PublishWord(slot, 4, RawWord(position, 4));
    PublishWord(slot, 8, RawWord(position, 8));
    const void* velocity = incoming.velocity;
    PublishWord(slot, 0x0c, RawWord(velocity, 0));
    PublishWord(slot, 0x10, RawWord(velocity, 4));
    const void* alternate = incoming.alternateAxis;
    PublishWord(slot, 0x14, RawWord(alternate, 0));
    const unsigned finalWord = RawWord(alternate, 4);
    const unsigned char flag = *(reinterpret_cast<volatile unsigned char*>(&incoming) + 16);
    PublishWord(slot, 0x18, finalWord);
    slot[0x1c] = 1;
    slot[0x1d] = flag;
}
int TrackStreamingPrediction::Priority(TrackStreamerSectionPrefix& section,
                                     TrackStreamingMotion* motion, unsigned char alternate) {
    auto& view = reinterpret_cast<SectionPriorityView&>(section);
    return ScoreStreamingMotion(view.position, view.scenery, motion, alternate);
}
short TrackStreamingPrediction::Zone(TrackStreamingMotion& motion) {
    return PredictStreamingZone({&streamer_,NextZone,ZoneAtPoint,ZoneSpeedLimit,ZoneBarrierCount,ZoneBarriers},motion);
}

__attribute__((naked)) void NFS_THISCALL PublishTrackStreamingMotion(
        TrackStreamer*, unsigned, const void*, const void*, const void*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[publish]\n\tleave\n\t.cfi_def_cfa %%esp,4\n\t.cfi_restore %%ebp\n\tret $20\n\t"
        : : [publish] "i" (&PublishIncoming) : "memory");
}
int NFS_STDCALL ScoreTrackStreamingMotion(TrackStreamerSectionPrefix* section,
                                         TrackStreamingMotion* motion, unsigned alternate) {
    return TrackStreamingPrediction::Priority(*section, motion,
                                              static_cast<unsigned char>(alternate));
}
short NFS_THISCALL PredictTrackStreamingZone(TrackStreamer* streamer,
                                            TrackStreamingMotion* motion) {
    return TrackStreamingPrediction(*streamer).Zone(*motion);
}
} // namespace nfs::world

NFS_BIND_CODE(0x007238d0, nfs::world::PublishTrackStreamingMotion);
NFS_DIAGNOSTIC_CODE(0x007238d0, nfs::world::PublishTrackStreamingMotion);
NFS_BIND_CODE(0x00728430, nfs::world::ScoreTrackStreamingMotion);
NFS_DIAGNOSTIC_CODE(0x00728430, nfs::world::ScoreTrackStreamingMotion);
NFS_BIND_CODE(0x0072db80, nfs::world::PredictTrackStreamingZone);
NFS_DIAGNOSTIC_CODE(0x0072db80, nfs::world::PredictTrackStreamingZone);
