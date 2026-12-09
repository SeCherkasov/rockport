#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::ReportMoment(unsigned residual) { ReportEngineSoundMoment(*this, residual); }
}
#else
#include "core/original_data/shared/text_tokens.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/audio/controllers/engine_sound_detail.h"
namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::audio {
using namespace enginedetail;
namespace {
// Raw message packaging retains the original Hash argument through seed reads,
// then three by-value quads and the native RET56 constructor. EBP is stable.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DeliverReport(unsigned event) {
    unsigned char message[0x48];
    asm volatile("movl %[event],%%esi\n\tpushl %[name]\n\tcall %P[hash]\n\tmovl %[seedY],%%ecx\n\t"
                 "movl %[seedZ],%%edx\n\taddl $4,%%esp\n\tpushl %%esi\n\tmovl %[seedW],%%esi\n\t"
                 "pushl $0\n\tsubl $16,%%esp\n\tmovl %%esp,%%ebx\n\tmovl %%eax,%%edi\n\t"
                 "movl %[seedX],%%eax\n\tmovl %%eax,(%%ebx)\n\tmovl %%ecx,4(%%ebx)\n\tmovl %%edx,8(%%ebx)\n\t"
                 "movl %%esi,12(%%ebx)\n\tsubl $16,%%esp\n\tmovl %%esp,%%ebx\n\tmovl %%eax,(%%ebx)\n\t"
                 "movl %%ecx,4(%%ebx)\n\tmovl %%edx,8(%%ebx)\n\tmovl %%esi,12(%%ebx)\n\tsubl $16,%%esp\n\t"
                 "movl %%esp,%%ebx\n\tmovl %%eax,(%%ebx)\n\tmovl %%ecx,4(%%ebx)\n\tmovl %%edx,8(%%ebx)\n\t"
                 "movl %%esi,12(%%ebx)\n\tleal %[message],%%ecx\n\tcall %P[build]\n\tmovl %%eax,%%ecx\n\t"
                 "movl %%edi,4(%%eax)\n\tcall %P[deliver]"
        : [message] "=m"(message)
        : [event] "m"(event), [name] "i"(NFS_AT_INT(momentStreamEventToken)), [hash] "i"(&::nfs::HashString),
          [seedX] "m"(::nfs::math::ZeroWordOperand<0>()), [seedY] "m"(::nfs::math::ZeroWordOperand<1>()),
          [seedZ] "m"(::nfs::math::ZeroWordOperand<2>()), [seedW] "m"(::nfs::math::ZeroWordOperand<3>()),
          [build] "i"(&::nfs::camera::ConstructGamePlayMoment), [deliver] "i"(&::nfs::frontend::Hermes_Message_Deliver)
        : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DeliverDestroyed(void* car) {
    Quad position; // Native frame fourth word is intentionally unwritten.
    unsigned char message[0x48];
    asm volatile("movl %[car],%%eax\n\tflds 68(%%eax)\n\tmovl 64(%%eax),%%ecx\n\tmovl 72(%%eax),%%edx\n\t"
                 "fchs\n\tpushl %[name]\n\tfstps %[posX]\n\tmovl %%ecx,%[posZ]\n\t"
                 "movl %%edx,%[posY]\n\tcall %P[hash]\n\tmovl %[seedY],%%ecx\n\tmovl %[seedZ],%%edx\n\t"
                 "movl %[seedW],%%edi\n\taddl $4,%%esp\n\tpushl $0xc565ac30\n\tpushl $0\n\t"
                 "movl %%eax,%%esi\n\tmovl %[seedX],%%eax\n\tsubl $16,%%esp\n\tmovl %%esp,%%ebx\n\t"
                 "movl %%eax,(%%ebx)\n\tmovl %%ecx,4(%%ebx)\n\tmovl %%edx,8(%%ebx)\n\tmovl %%edi,12(%%ebx)\n\t"
                 "subl $16,%%esp\n\tmovl %%esp,%%ebx\n\tmovl %%eax,(%%ebx)\n\tmovl %%ecx,4(%%ebx)\n\t"
                 "movl %%edx,8(%%ebx)\n\tmovl %%edi,12(%%ebx)\n\tleal %[position],%%ecx\n\tmovl (%%ecx),%%eax\n\t"
                 "movl 4(%%ecx),%%edx\n\tmovl 8(%%ecx),%%edi\n\tmovl 12(%%ecx),%%ecx\n\tsubl $16,%%esp\n\t"
                 "movl %%eax,(%%esp)\n\tmovl %%edx,4(%%esp)\n\tmovl %%edi,8(%%esp)\n\tmovl %%ecx,12(%%esp)\n\t"
                 "leal %[message],%%ecx\n\tcall %P[build]\n\tmovl %%eax,%%ecx\n\tmovl %%esi,4(%%eax)\n\t"
                 "call %P[deliver]"
        : [message] "=m"(message), [position] "=m"(position), [posX] "=m"(position.x),
          [posY] "=m"(position.y), [posZ] "=m"(position.z)
        : [car] "m"(car), [name] "i"(NFS_AT_INT(momentStreamEventToken)), [hash] "i"(&::nfs::HashString),
          [seedX] "m"(::nfs::math::ZeroWordOperand<0>()), [seedY] "m"(::nfs::math::ZeroWordOperand<1>()),
          [seedZ] "m"(::nfs::math::ZeroWordOperand<2>()), [seedW] "m"(::nfs::math::ZeroWordOperand<3>()),
          [build] "i"(&::nfs::camera::ConstructGamePlayMoment), [deliver] "i"(&::nfs::frontend::Hermes_Message_Deliver)
        : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void EngineSoundController::ReportMoment(unsigned residualEvent) {
    void* owner = base.owner;
    Hold(owner);
    const int kind = At<int>(At<void*>(owner, 0x34), 0x1e8);
    if ((kind != 1 && kind != 2) || reported != 0) return;
    reported = 1;
    const int again = At<int>(At<void*>(owner, 0x34), 0x1e8);
    unsigned event = again == 1 ? 0xbc2dfa2fu : residualEvent;
    if (again == 2) event = 0xbae41d1bu;
    DeliverReport(event);
}
void EngineSoundController::VehicleDestroyed(void* message) {
    void* car = At<void*>(base.owner, 0x34);
    if (car == nullptr || At<unsigned>(car, 0x234) != At<unsigned>(message, 0x10) ||
        At<int>(car, 0x228) != 0) return;
    DeliverDestroyed(At<void*>(base.owner, 0x34));
}
}  // namespace nfs::audio

#endif
