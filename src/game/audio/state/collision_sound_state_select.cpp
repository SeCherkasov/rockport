#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/state/collision_sound_state_detail.h"
namespace nfs::audio {
using namespace collisionstatedetail;
bool CollisionSoundStateManager::HasRecentPair(void* head, void* subject, volatile unsigned& subjectWord) {
    // The native empty-list path never reads the incoming subject.
    if (head==nullptr || (Word(subject,0xec)&2u)==0) return false;
    for(void* state=head;state!=nullptr;state=Pointer(state,4)) {
        if(Byte(state,0x38)==0) continue;
        void* const other=Pointer(state,0x44);
        const unsigned tick=Word(reinterpret_cast<void*>(NFS_AT_INT(publishedWorldClockTicks)));
        const unsigned ageWord=tick-Word(other,0x80);
        // Native4D9A75 reuses the physical incoming subject word as FILD scratch.
        subjectWord=ageWord;
        const unsigned heldAgeWord=subjectWord;
        const long double age=std::bit_cast<int>(heldAgeWord);
        const float scale=Constant(NFS_AT_INT(sharedQuarterMillisecond));
        const long double seconds=age*scale;
        const float lifetime=Constant(NFS_AT_INT(sharedFloatQuarter));
        if(seconds>lifetime) continue;
        const unsigned flags=Word(other,0xec);
        if((flags&2u)==0 || (flags&0x200u)!=0) continue;
        const long double mineHeight=std::bit_cast<int>(Word(subject,0xd4));
        if(mineHeight>Constant(NFS_AT_INT(sharedFloat70))) {
            const long double otherHeight=std::bit_cast<int>(Word(other,0xd4));
            if(otherHeight<Constant(NFS_AT_INT(sharedFloat70))) continue;
        }
        const unsigned otherFirst=Word(other,0x104);
        const unsigned mineFirst=Word(subject,0x104);
        if(mineFirst==otherFirst) {
            const unsigned mineSecond=Word(subject,0x108);
            const unsigned otherSecond=Word(other,0x108);
            if(mineSecond==otherSecond) return true;
        }
        const unsigned otherSecond=Word(other,0x108);
        if(mineFirst==otherSecond && Word(subject,0x108)==otherFirst) return true;
    }
    return false;
}
void* CollisionSoundStateManager::FindIdle(void* head) {
    for(void* state=head;state!=nullptr;state=Pointer(state,4)) if(Byte(state,0x38)==0) return state;
    return nullptr;
}
void* CollisionSoundStateManager::ReplaceLowerPriority(void* head,void* subject) {
    const int incoming=::nfs::sweep24::GetCollisionPriority(subject);
    void* best=nullptr;
    int lowest=11;
    for(void* state=head;state!=nullptr;state=Pointer(state,4)) {
        if(Byte(state,0x38)==0) continue;
        const int priority=::nfs::sweep24::GetCollisionPriority(Pointer(state,0x44));
        if(priority<lowest) { best=state; lowest=priority; }
    }
    if(incoming<=lowest) return nullptr;
    void* const table=Pointer(best);
    reinterpret_cast<void NFS_THISCALL(*)(void*)>(Word(table,0x1c))(best);
    return best;
}
void* CollisionSoundStateManager::GetFreeState(volatile unsigned& subjectWord) {
    // The same captured list head is reused across the priority callbacks.
    void* const head=Pointer(this,0x10);
    void* const subject=reinterpret_cast<void*>(subjectWord);
    if(HasRecentPair(head,subject,subjectWord)) return nullptr;
    if(void* const idle=FindIdle(head)) return idle;
    return ReplaceLowerPriority(head,subject);
}
}
