#include "game/audio/banks/aems_callback_tables.h"
#include "game/audio/players/aems_bank_player_detail.h"
namespace nfs::video { int ClearSelectedEntry_81a42f(void*); }
namespace nfs::audio::aems_player_detail {
AEMS_KERNEL int ResetPlayer(AemsBankPlayer* player) {
    AEMS_FRAME;
    int answer;
    asm volatile("push %%esi\n\tcall %P[reset]\n\tadd $4,%%esp"
      : "=a"(answer) : "S"(player),[reset] "i"(&video::ClearSelectedEntry_81a42f)
      : "ecx","edx","cc","memory",AEMS_X87);
    return answer;
}
}
namespace nfs::audio {
using namespace aems_player_detail;
namespace {
// Cdecl handler target is read while the original argument is pending.
AEMS_KERNEL int CallPlayer(AemsBankPlayer* player,int kind,unsigned address) {
    AEMS_FRAME;
    const unsigned table=address;
    int answer;
    asm volatile("push %%esi\n\tmov %[table],%%edx\n\tcall *(%%edx,%%edi,4)\n\tadd $4,%%esp"
      : "=a"(answer) : "S"(player),"D"(kind),[table] "b"(table)
      : "ecx","edx","cc","memory",AEMS_X87);
    return answer;
}
AEMS_KERNEL void StopPlayer(AemsBankPlayer* player,int kind) {
    AEMS_FRAME;
    const unsigned table=reinterpret_cast<unsigned>(AemsCallbacks().stopPlayer);
    asm volatile("push %%esi\n\tmov %[table],%%edx\n\tcall *(%%edx,%%edi,4)\n\t"
      "push %%esi\n\tcall %P[reset]\n\tadd $8,%%esp"
      : : "S"(player),"D"(kind),[table] "b"(table),[reset] "i"(&video::ClearSelectedEntry_81a42f)
      : "eax","ecx","edx","cc","memory",AEMS_X87);
}
AEMS_KERNEL int OpenEntry(AemsBankPlayer* player,void* entry) {
    AEMS_FRAME;
    const unsigned table=reinterpret_cast<unsigned>(AemsCallbacks().openEntry);
    int answer;
    asm volatile("movb (%%edi),%%cl\n\tmovb %%cl,0x10(%%esi)\n\tpush %%edi\n\t"
      "movsbl %%cl,%%ecx\n\tpush %%esi\n\tmov %[table],%%edx\n\tcall *(%%edx,%%ecx,4)\n\t"
      "add $8,%%esp\n\tmov %%eax,8(%%esi)"
      : "=a"(answer) : "S"(player),"D"(entry),[table] "b"(table)
      : "ecx","edx","cc","memory",AEMS_X87);
    return answer;
}
AEMS_KERNEL void PausePlayer(AemsBankPlayer* player,int kind) {
    AEMS_FRAME;
    const unsigned table=reinterpret_cast<unsigned>(AemsCallbacks().pausePlayer);
    asm volatile("push 8(%%esi)\n\tmov %[table],%%edx\n\tcall *(%%edx,%%edi,4)\n\tadd $4,%%esp"
      : : "S"(player),"D"(kind),[table] "b"(table)
      : "eax","ecx","edx","cc","memory",AEMS_X87);
}
}
int AemsBankPlayer::ResetPlayback() {
    auto& state=*static_cast<volatile AemsBankPlayer*>(this);
    const unsigned char report=state.reportPosition;
    state.playbackKind=-1;
    if(report!=0) {
        auto* position=reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(Parameters())+
            static_cast<unsigned>(state.parameterCount)*12u);
        position[1]=0;
        position[0]=0;
    }
    return 0;
}
void AemsBankPlayer::StartOrResume(signed char current,signed char kind) {
    if(kind>=0) {CallPlayer(this,kind,reinterpret_cast<unsigned>(AemsCallbacks().resumePlayer));return;}
    auto& state=*static_cast<volatile AemsBankPlayer*>(this);
    if(current==2 && state.previousState==1) return;
    void* const list=state.entries;
    int pick=state.selectedEntry;
    const int size=At<volatile int>(list,0);
    if(pick>=size) pick=Signed(static_cast<unsigned>(size)-1u);
    else if(pick<0) pick=0;
    void* const entry=reinterpret_cast<void*>(reinterpret_cast<unsigned>(list)+static_cast<unsigned>(pick)*12u+4u);
    const int opened=OpenEntry(this,entry);
    if(opened<0) ResetPlayer(this);
}
void AemsBankPlayer::PublishState(int wanted) {
    auto& state=*static_cast<volatile AemsBankPlayer*>(this);
    state.previousState=static_cast<unsigned char>(state.currentState);
    state.currentState=static_cast<signed char>(wanted);
}
int AemsBankPlayer::AdvancePlayback() {
    auto& state=*static_cast<volatile AemsBankPlayer*>(this);
    int wanted=state.wantedState;
    if(wanted<0) wanted=0;
    else if(wanted>2) wanted=2;
    asm volatile("" : "+r"(wanted) : : "memory");
    const signed char current=state.currentState;
    if(wanted!=current) {
        const signed char kind=state.playbackKind;
        if(wanted==0) {if(kind>=0) StopPlayer(this,kind);}
        else if(wanted==1) StartOrResume(current,kind);
        else if(kind>=0) PausePlayer(this,kind);
        PublishState(wanted);
    }
    int answer=wanted;
    if(wanted==1) {
        const signed char kind=state.playbackKind;
        if(kind>=0) answer=CallPlayer(this,kind,reinterpret_cast<unsigned>(AemsCallbacks().advancePlayer));
    }
    if(state.playbackKind<0) answer=0;
    return answer;
}
}
