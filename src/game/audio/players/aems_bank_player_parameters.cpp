#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/formats/audio_parameter_record.h"
#include "game/audio/players/aems_bank_player_detail.h"
#include "game/audio/voices/voice_description_table.h"
namespace nfs::audio {
using namespace aems_player_detail;
namespace {
struct EventRecord { unsigned char bytes[0x18]; };
AEMS_KERNEL AemsBankPlayer* BeginEvent(volatile unsigned* words,EventRecord* event,unsigned* count) {
    AEMS_FRAME;
    unsigned player,initialCount;
    asm volatile("push %%edi\n\tcall %P[reset]\n\tmov (%%esi),%%eax\n\t"
      "movzbl 0xe(%%eax),%%edx\n\tadd $4,%%esp\n\tmovb $0,5(%%edi)\n\tmov %%edx,%[count]"
      : "=a"(player),[count] "=m"(initialCount)
      : "S"(words),"D"(event),[reset] "i"(&AudioParameterRecord::Reset)
      : "ecx","edx","cc","memory",AEMS_X87);
    *count=initialCount;
    return reinterpret_cast<AemsBankPlayer*>(player);
}
AEMS_KERNEL unsigned ApplyEventParameter(AemsBankPlayer* player,AemsParameter* parameter,EventRecord* event) {
    AEMS_FRAME;
    const unsigned record=reinterpret_cast<unsigned>(event),table=NFS_AT(data_0090BBC0);
    unsigned count;
    asm volatile("push 8(%%esi)\n\tpush %[record]\n\tmovzbl (%%esi),%%eax\n\t"
      "mov %[table],%%edx\n\tcall *(%%edx,%%eax,4)\n\tmov 8(%%esi),%%eax\n\t"
      "mov %%eax,4(%%esi)\n\tmovzbl 0xe(%%edi),%%eax\n\tadd $8,%%esp"
      : "=a"(count) : "S"(parameter),"D"(player),[record] "r"(record),[table] "b"(table)
      : "ecx","edx","cc","memory",AEMS_X87);
    return count;
}
AEMS_KERNEL int PostEvent(AemsBankPlayer* player,EventRecord* event,volatile unsigned* incoming) {
    AEMS_FRAME;
    int result;
    asm volatile("push %%edi\n\tmov 4(%%esi),%%eax\n\tpush 4(%%eax)\n\t"
      "mov (%%ebx),%%eax\n\tpush 0x40(%%eax)\n\tcall %P[post]\n\tadd $12,%%esp"
      : "=a"(result) : "b"(player),"D"(event),"S"(incoming),[post] "i"(&VoiceGroupPlayback::PostBankEvent)
      : "ecx","edx","cc","memory",AEMS_X87);
    return result;
}
AEMS_KERNEL unsigned SetLevels(int voice,int first,int second) {
    AEMS_FRAME;
    const int firstValue=first,channel=voice;
    unsigned result;
    asm volatile("push %[first]\n\tpush %[voice]\n\tcall %P[scale]\n\t"
      "push %%edi\n\tpush %[voice]\n\tcall %P[level]\n\tadd $16,%%esp"
      : "=a"(result) : [first] "r"(firstValue),[voice] "b"(channel),"D"(second),
        [scale] "i"(&VoiceDescriptionTable::SetScaleWord),[level] "i"(&VoiceDescriptionTable::SetChannelLevelRaw)
      : "ecx","edx","cc","memory",AEMS_X87);
    return result;
}
AEMS_KERNEL void ApplyWanted(AemsParameter* parameter,int voice,int wanted) {
    AEMS_FRAME;
    const unsigned handlers=NFS_AT(data_0090BB90);
    const int heldWanted=wanted;
    asm volatile("movzbl (%%esi),%%ecx\n\tpush %[wanted]\n\tpush %%edi\n\t"
      "mov %[handlers],%%edx\n\tcall *(%%edx,%%ecx,4)\n\tmov 8(%%esi),%%eax\n\t"
      "add $8,%%esp\n\tmov %%eax,4(%%esi)"
      : : "S"(parameter),"D"(voice),[handlers] "b"(handlers),[wanted] "m"(heldWanted)
      : "eax","ecx","edx","cc","memory",AEMS_X87);
}
}
AemsParameter* AemsBankPlayer::Parameters() {
    return reinterpret_cast<AemsParameter*>(reinterpret_cast<unsigned char*>(this)+0x1c);
}
int AemsBankPlayer::ApplyEvent(volatile unsigned* incoming) {
    EventRecord event;
    unsigned count;
    AemsBankPlayer* const player=BeginEvent(incoming,&event,&count);
    auto* parameter=player->Parameters();
    unsigned index=0;
    while(Signed(index)<static_cast<int>(count)) {
        count=ApplyEventParameter(player,parameter,&event);
        parameter=reinterpret_cast<AemsParameter*>(reinterpret_cast<unsigned>(parameter)+12u);
        ++index;
    }
    return PostEvent(player,&event,incoming);
}
unsigned AemsBankPlayer::ApplyEntryLevels(volatile unsigned* incoming) {
    auto* const player=Capture(incoming);
    int voice=ValidateHandle_81f7cb(static_cast<volatile AemsBankPlayer*>(player)->handle);
    asm volatile("" : "+r"(voice) : : "memory");
    if(voice<0) return static_cast<unsigned>(voice);
    incoming[0]=0;
    auto* parameter=player->Parameters();
    int first=0x1000,second=0x7fff;
    unsigned count=static_cast<volatile AemsBankPlayer*>(player)->parameterCount;
    while(Signed(incoming[0])<static_cast<int>(count)) {
        auto& value=*static_cast<volatile AemsParameter*>(parameter);
        const unsigned kind=value.kind;
        if(kind==0) {first=value.wanted;value.applied=first;}
        else if(kind==2) {second=value.wanted;value.applied=second;}
        count=static_cast<volatile AemsBankPlayer*>(player)->parameterCount;
        parameter=reinterpret_cast<AemsParameter*>(reinterpret_cast<unsigned>(parameter)+12u);
        incoming[0]=incoming[0]+1u;
    }
    return SetLevels(voice,first,second);
}
int AemsBankPlayer::RefreshBank(volatile unsigned* incoming) {
    auto* const player=Capture(incoming);
    int voice=ValidateHandle_81f7cb(static_cast<volatile AemsBankPlayer*>(player)->handle);
    asm volatile("" : "+r"(voice) : : "memory");
    auto* parameter=player->Parameters();
    if(voice<0) return ResetPlayer(player);
    incoming[0]=0;
    unsigned count=static_cast<volatile AemsBankPlayer*>(player)->parameterCount;
    while(Signed(incoming[0])<static_cast<int>(count)) {
        auto& value=*static_cast<volatile AemsParameter*>(parameter);
        const int wanted=value.wanted;
        if(wanted!=value.applied) ApplyWanted(parameter,voice,wanted);
        count=static_cast<volatile AemsBankPlayer*>(player)->parameterCount;
        parameter=reinterpret_cast<AemsParameter*>(reinterpret_cast<unsigned>(parameter)+12u);
        incoming[0]=incoming[0]+1u;
    }
    if(static_cast<volatile AemsBankPlayer*>(player)->reportPosition!=0)
        player->UpdatePosition(parameter,voice,incoming);
    return 1;
}
AEMS_KERNEL void AemsBankPlayer::UpdatePosition(AemsParameter* position,int voice,volatile unsigned* scratch) {
    AEMS_FRAME;
    auto* record=Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()))+static_cast<unsigned>(voice)*0x90u;
    const int channel=voice;
    struct {int position;int rounded;} slots;
    asm volatile("push %[voice]\n\tmovzwl 0x20(%%esi),%%eax\n\tmov %%eax,(%%ebx)\n\t"
      "fildl (%%ebx)\n\tfdivrs %[thousand]\n\tfstps (%%ebx)\n\tcall %P[position]\n\t"
      "mov %%eax,%[positionWord]\n\tfildl %[positionWord]\n\tadd $4,%%esp\n\t"
      "fmuls (%%ebx)\n\tfstps %[positionWord]\n\tflds %[positionWord]\n\tfistpl %[rounded]\n\t"
      "mov %[rounded],%%ecx\n\tmov %%ecx,4(%%edi)\n\tcmpl $0,0x18(%%esi)\n\tjg 1f\n\t"
      "mov 0x14(%%esi),%%ecx\n\tsub %%eax,%%ecx\n\tmov %%ecx,%[rounded]\n\tfildl %[rounded]\n\t"
      "test %%ecx,%%ecx\n\tjns 2f\n\tfadds %[bias]\n2:\n\tfmuls (%%ebx)\n\tfstps (%%ebx)\n\t"
      "flds (%%ebx)\n\tfistpl %[rounded]\n\tmov %[rounded],%%eax\n\tmov %%eax,(%%edi)\n\tjmp 3f\n1:\n\tmovl $0,(%%edi)\n3:"
      : [positionWord] "=m"(slots.position),[rounded] "=m"(slots.rounded)
      : "S"(record),"D"(position),"b"(scratch),[voice] "m"(channel),[position] "i"(&Position_81f7ff),
        [thousand] "m"(NFS_OBJ(sharedMillisecondsPerSecond)),[bias] "m"(NFS_OBJ(sharedUnsigned32WrapFloat))
      : "eax","ecx","edx","cc","memory",AEMS_X87);
}
}
