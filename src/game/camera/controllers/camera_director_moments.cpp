#include "core/original_data/shared/text_tokens.h"
#include "game/audio/original_data/misc_sound_name.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/camera/controllers/camera_moment_messages.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::message {
unsigned* MGamePlayMoment__GetKind(unsigned*);
void* NFS_THISCALL MMiscSound_MMiscSound(void*, unsigned);
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }

namespace nfs::camera {
namespace {
struct MiscSoundMessage {
    volatile unsigned kind;
    volatile unsigned subject;
    volatile unsigned byteSize;
    volatile unsigned unk0c;
    volatile unsigned payload;
};
struct DirectorMomentFrame {
    MiscSoundMessage sound;
    GamePlayMomentMessage moment;
};
static_assert(sizeof(DirectorMomentFrame) == 0x5c);
static_assert(offsetof(DirectorMomentFrame, moment) == 0x14);

// Native leaves the GetKind argument pending through header publication and
// the first incoming read. Keep that interval while returning the held a1.
__attribute__((naked, noipa))
unsigned PublishMomentKind(GamePlayMomentMessage*,
                           const volatile CameraMomentArguments*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "subl $4,%%esp\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-20\n\t"
        "movl 8(%%ebp),%%esi\n\tmovl 12(%%ebp),%%edi\n\t"
        "leal -4(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[kind]\n\t"
        "movl -4(%%ebp),%%ecx\n\tmovl %%ecx,(%%esi)\n\t"
        "movl 4(%%edi),%%eax\n\taddl $4,%%esp\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [kind] "i"(&message::MGamePlayMoment__GetKind) : "memory");
}

__attribute__((noipa))
void* InitializeMomentArguments(GamePlayMomentMessage* message,
                               const volatile CameraMomentArguments* actual) {
    message->Initialize(*actual);
    return message;
}

// The hash argument remains pending through the first three seed reads.
// The low seed word is read only after kind/zero and the final quad are
// pending. All three outgoing quads contain those same four held raw words.
__attribute__((naked, noipa))
void PostMomentEnd(GamePlayMomentMessage*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-20\n\t"
        "pushl $%c[text]\n\tcall %c[hash]\n\t"
        "movl %c[seed1],%%ecx\n\tmovl %c[seed2],%%edx\n\t"
        "movl %c[seed3],%%esi\n\taddl $4,%%esp\n\t"
        "pushl $0x88bff834\n\tpushl $0\n\tsubl $16,%%esp\n\t"
        "movl %%esp,%%edi\n\tmovl %%eax,%%ebx\n\t"
        "movl %c[seed0],%%eax\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%ecx,4(%%edi)\n\t"
        "movl %%edx,8(%%edi)\n\tmovl %%esi,12(%%edi)\n\t"
        "subl $16,%%esp\n\tmovl %%esp,%%edi\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%ecx,4(%%edi)\n\t"
        "movl %%edx,8(%%edi)\n\tmovl %%esi,12(%%edi)\n\t"
        "subl $16,%%esp\n\tmovl %%esp,%%edi\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%ecx,4(%%edi)\n\t"
        "movl %%edx,8(%%edi)\n\tmovl 8(%%ebp),%%ecx\n\t"
        "movl %%esi,12(%%edi)\n\tcall %c[construct]\n\t"
        "movl %%eax,%%ecx\n\tmovl %%ebx,4(%%eax)\n\tcall %c[deliver]\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [text] "i"(NFS_AT(momentStreamEventToken)), [hash] "i"(&HashString),
            [seed0] "i"(::nfs::math::zeroWordOperandAddress<0>),
            [seed1] "i"(::nfs::math::zeroWordOperandAddress<1>),
            [seed2] "i"(::nfs::math::zeroWordOperandAddress<2>),
            [seed3] "i"(::nfs::math::zeroWordOperandAddress<3>),
            [construct] "i"(&ConstructGamePlayMoment),
            [deliver] "i"(&frontend::Hermes_Message_Deliver)
        : "memory");
}
} // namespace

void GamePlayMomentMessage::Initialize(
        const volatile CameraMomentArguments& actual) {
    // Native pipelines the next raw read ahead of the preceding store.
    // These volatile accesses also preserve incoming/output aliasing.
    const unsigned a1 = PublishMomentKind(this, &actual);
    subject = 0;
    unk0c = 0;
    const unsigned a0 = actual.blocks[0].words[0];
    payload.blocks[0].words[0] = a0;
    const unsigned a2 = actual.blocks[0].words[2];
    payload.blocks[0].words[1] = a1;
    const unsigned a3 = actual.blocks[0].words[3];
    payload.blocks[0].words[2] = a2;
    const unsigned a4 = actual.blocks[1].words[0];
    payload.blocks[0].words[3] = a3;
    const unsigned a5 = actual.blocks[1].words[1];
    payload.blocks[1].words[0] = a4;
    const unsigned a6 = actual.blocks[1].words[2];
    payload.blocks[1].words[1] = a5;
    const unsigned a7 = actual.blocks[1].words[3];
    payload.blocks[1].words[2] = a6;
    const unsigned a8 = actual.blocks[2].words[0];
    payload.blocks[1].words[3] = a7;
    const unsigned a9 = actual.blocks[2].words[1];
    payload.blocks[2].words[0] = a8;
    const unsigned a10 = actual.blocks[2].words[2];
    payload.blocks[2].words[1] = a9;
    const unsigned a11 = actual.blocks[2].words[3];
    payload.blocks[2].words[2] = a10;
    const unsigned a13 = actual.word44;
    payload.blocks[2].words[3] = a11;
    const unsigned a12 = actual.word40;
    payload.word44 = a13;
    byteSize = 0x48;
    payload.word40 = a12;
}

// The front borrows the actual native packet, rather than creating fourteen
// C++ copies before the kind callback. EBP fixes both its address and CFA.
__attribute__((naked, noipa))
void* NFS_THISCALL ConstructGamePlayMoment(void*,
        unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned,
        unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[initialize]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $56"
        : : [initialize] "i"(&InitializeMomentArguments) : "memory");
}

void CameraAI_Director::ResetMomentStream() {
    unsigned char skip;
    asm volatile("flds %[count]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tsetp %[skip]"
        : [skip] "=qm"(skip)
        : [count] "m"(blendCountdown),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
        : "eax", "cc", "memory");
    if (skip != 0) return;

    DirectorMomentFrame frame;
    PostMomentEnd(&frame.moment);
    const unsigned sound = HashString(reinterpret_cast<const char*>(
        NFS_AT(miscSoundName)));
    auto* const built = static_cast<MiscSoundMessage*>(
        message::MMiscSound_MMiscSound(&frame.sound, 1));
    built->subject = sound;
    frontend::Hermes_Message_Deliver(built);
    blendCountdown = 2.5f;
    carriedWord = 0x3f000000u;
}

void NFS_THISCALL ResetCameraDirectorMomentStream(CameraAI_Director* self) {
    self->ResetMomentStream();
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00469B90, nfs::camera::ConstructGamePlayMoment);
NFS_DIAGNOSTIC_CODE(0x00469B90, nfs::camera::ConstructGamePlayMoment);
NFS_BIND_CODE(0x00469EC0, nfs::camera::ResetCameraDirectorMomentStream);
NFS_DIAGNOSTIC_CODE(0x00469EC0, nfs::camera::ResetCameraDirectorMomentStream);
