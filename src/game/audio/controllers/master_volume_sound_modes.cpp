#if defined(__i386__)
#include "game/video/playback/movie_playback_state.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/controllers/master_volume_sound_detail.h"
#include "game/audio/controllers/master_volume_mode_flags.h"
namespace nfs { unsigned HashString(const char*); }
namespace nfs::message { void* NFS_THISCALL Post_654af0(void*, unsigned); }
namespace nfs::audio {
void* NFS_THISCALL Construct_4b5900(void*, unsigned char);
namespace {
using namespace mastervolumedetail;
// The hash destination is a real pending dispatch word, initially the captured
// owner. Construct RET4 consumes only the flag; Post RET4 consumes this word.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SendBreaker(void* owner, unsigned flag) {
    unsigned record[5];
    unsigned* buffer = record;
    asm volatile(
        "pushl %%edi\n\tmovl %%esp,%%edi\n\tpushl %[name]\n\tcall %P[hash]\n\t"
        "addl $4,%%esp\n\tpushl %%ebx\n\tmovl %%eax,(%%edi)\n\tmovl %%esi,%%ecx\n\t"
        "call %P[construct]\n\tmovl %%eax,%%ecx\n\tcall %P[post]"
        : "+D"(owner), "+S"(buffer), "+b"(flag)
        : [name] "i"(NFS_AT_INT(rdata_00896DEC)), [hash] "i"(&::nfs::HashString),
          [construct] "i"(&Construct_4b5900), [post] "i"(&message::Post_654af0)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
namespace {
struct ModeContext {
    MasterVolumeSoundController* controller;
    unsigned Mode() const {return Word(Pointer(NFS_AT_INT(bss_00911FA8)),0x70);}
    unsigned Requested() const {return Word(&SoundChannelFlags::Masks().requested);}
    bool MovieFive() const {
        void* const movie=Pointer(static_cast<int>(NFS_ADDR(::nfs::video::MoviePlayback().player)));
        return movie!=nullptr&&Word(movie,0x11c)==5u;
    }
    void Publish(unsigned slot,unsigned value) {
        mastervolumedetail::Publish(controller,slot*4,value);
    }
    void PostBreaker(bool breaker) {
        void* const owner=Pointer(NFS_AT_INT(bss_00911FA8));
        if((Word(owner,0x74)==10u)!=breaker)SendBreaker(owner,breaker?1u:0u);
    }
};
}
void MasterVolumeSoundController::UpdateModeFlags() {
    ModeContext context{this};
    PublishMasterVolumeModeFlags(context);
}

void MasterVolumeSoundController::Update() {
    UpdateChannelLevels();
    UpdateModeFlags();
    UpdateFinalLevels();
}
}  // namespace nfs::audio

#endif
