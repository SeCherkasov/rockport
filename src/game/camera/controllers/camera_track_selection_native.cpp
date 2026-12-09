#if defined(__x86_64__)
#include "game/camera/controllers/camera_track_selection.h"
#include "game/camera/controllers/camera_cut_track.h"
#include "game/camera/views/camera_track_filter.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/random.h"
#include <bit>
#include <cstdint>

namespace nfs::camera {
namespace {
CameraTrackSelectionRuntime runtime{};
struct RecentTracks {
    unsigned next{};
    const void* tracks[3]{};
} recent;
struct Candidate {
    CameraCutTrack* track;
    unsigned weight;
    unsigned char flag;
};
int Add(int first,int second) {
    return std::bit_cast<int>(unsigned(first)+unsigned(second));
}
CameraTrackKind& Kind(unsigned key) {
    for(unsigned index=0;index<6;++index)
        if(runtime.kinds[index].key==key)return runtime.kinds[index];
    // An unregistered key violates the same required descriptor contract.
    return *static_cast<CameraTrackKind*>(nullptr);
}
CameraCutTrack* TrackAt(ICERecord& group,unsigned index) {
    auto* const head=reinterpret_cast<CameraCutTrack*>(&group.links);
    auto* track=reinterpret_cast<CameraCutTrack*>(group.links.next);
    for(unsigned taken=0;track!=head && taken!=index;++taken)track=track->next;
    return track==head?nullptr:track;
}
template<class Real>math::Calculation Round(math::Calculation value) {
    return math::RoundCalculation<Real>(value);
}
template<class Real>void* Choose(CameraTrackSelectionArguments& arguments) {
    if(arguments.subject==nullptr)return nullptr;
    const int initialCount=arguments.count;
    volatile float total=0.0f;
    auto* weights=static_cast<float*>(runtime.allocate(runtime.context,unsigned(initialCount)*4u));
    ICERecord* const weightGroups=arguments.groups;
    for(int index=0;index<initialCount;index=Add(index,1)) {
        auto* callback=Kind(weightGroups[index].key).weight;
        math::Calculation weight=callback?callback(arguments.subject):0.0;
        if(*runtime.bonus)weight=Round<Real>(weight+math::Calculation(0.1f));
        if(weight>=math::Calculation(0.1f)) {
            weights[index]=math::StoreCalculation32(weight);
            total=Round<Real>(weight+math::Calculation(total));
        } else weights[index]=0.0f;
    }
    CameraCutTrack* result=nullptr;
    if(total>0.0f) {
        int room=0;
        ICERecord* const countedGroups=arguments.groups;
        for(int index=0;index<initialCount;index=Add(index,1))
            if(weights[index]>0.0f)room=Add(room,std::bit_cast<int>(unsigned(countedGroups[index].linkedCount)));
        if(room>0) {
            auto* candidates=static_cast<Candidate*>(runtime.allocate(runtime.context,std::size_t(unsigned(room))*sizeof(Candidate)));
            ICERecord* group=arguments.groups;
            int taken=0;
            int index=0;
            do {
                volatile float weight=weights[index];
                if(weight>0.0f) {
                    const int first=taken;
                    int node=0;
                    int count=std::bit_cast<int>(unsigned(group->linkedCount));
                    if(count>0)do {
                        CameraCutTrack* track=TrackAt(*group,unsigned(node));
                        if(track->count>=1) {
                            const char* name=reinterpret_cast<const char*>(track->RecordAt(0));
                            if(*name) {
                                auto* flag=Kind(group->key).flag;
                                *runtime.directionFlip=flag?flag(arguments.subject):0;
                                bool accept=true;
                                if(!(weight>=10.0f)) {
                                    accept=TestCameraTrackView(name,arguments.subject);
                                    if(accept)accept=!ICEManager::WasTrackRecentlyUsed(track);
                                }
                                if(accept) {
                                    candidates[taken]={track,std::bit_cast<unsigned>(float(weight)),*runtime.directionFlip};
                                    taken=Add(taken,1);
                                }
                                *runtime.directionFlip=0;
                            }
                        }
                        count=std::bit_cast<int>(unsigned(group->linkedCount));
                        node=Add(node,1);
                    } while(node<count);
                    const int added=std::bit_cast<int>(unsigned(taken)-unsigned(first));
                    if(added>0) {
                        volatile float share=Round<Real>(math::Calculation(1)/math::Calculation(added));
                        for(int entry=first;entry<taken;entry=Add(entry,1)) {
                            const float value=std::bit_cast<float>(candidates[entry].weight);
                            const float scaled=math::StoreCalculation32(Round<Real>(math::Calculation(share)*math::Calculation(value)));
                            candidates[entry].weight=std::bit_cast<unsigned>(scaled);
                        }
                    }
                }
                index=Add(index,1);
                ++group;
                if(index>=arguments.count)break;
            } while(true);
            if(taken>0) {
                math::Calculation roll=math::RandomScaled(total);
                int selected=0;
                for(;selected<taken;selected=Add(selected,1)) {
                    const float weight=std::bit_cast<float>(candidates[selected].weight);
                    if(roll<math::Calculation(weight))break;
                    roll=Round<Real>(roll-math::Calculation(weight));
                }
                if(selected==taken)selected=0;
                result=candidates[selected].track;
                *runtime.directionFlip=candidates[selected].flag;
                if(result==nullptr) {
                    result=candidates[0].track;
                    *runtime.directionFlip=candidates[0].flag;
                }
            }
            runtime.release(runtime.context,candidates);
        }
    }
    runtime.release(runtime.context,weights);
    return result;
}
}
void SetCameraTrackSelectionRuntime(const CameraTrackSelectionRuntime& value) { runtime=value; }
void* CameraTrackSelection::Choose(CameraTrackSelectionArguments& arguments) {
    return math::WithPrecision([&]<class Real>() {return camera::Choose<Real>(arguments);});
}
void* CameraTrackSelection::Choose(void* subject,ICERecord* groups,int count) {
    CameraTrackSelectionArguments arguments{subject,groups,count};
    return Choose(arguments);
}
void* Choose_4804a0(void* subject,unsigned char* groups,int count) {
    return CameraTrackSelection::Choose(subject,reinterpret_cast<ICERecord*>(groups),count);
}
bool ICEManager::WasTrackRecentlyUsed(const void* track) {
    for(const auto* previous:recent.tracks)if(previous==track)return true;
    return false;
}
unsigned ICEManager::RememberTrack(const void* track) {
    recent.tracks[recent.next]=track;
    const unsigned advanced=recent.next+1u;
    recent.next=std::bit_cast<int>(advanced)>=3?0:advanced;
    return advanced;
}
unsigned ICEManager::ClearRecentTracks() {
    recent.next=0;
    for(auto*& track:recent.tracks)track=nullptr;
    return 0;
}
}
#endif
