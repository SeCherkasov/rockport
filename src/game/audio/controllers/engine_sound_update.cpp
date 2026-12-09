#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::PublishPosition() { PublishEngineSoundPosition(*this); }
void EngineSoundController::RunMixerStages(unsigned word) {
    UpdateOscillators(word); UpdateCompression(word); UpdateRpm(word);
    UpdateTorque(); UpdateVolume(); UpdateFilter(); UpdateRedline(word);
}
void EngineSoundController::Update(const volatile unsigned& word, unsigned residual) {
    UpdateEngineSound(*this, word, residual);
}
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/controllers/engine_sound_detail.h"
namespace nfs::math { void NormaliseThree(float*, const float*); }
namespace nfs::audio {
using namespace enginedetail;
namespace {
struct PositionFrame { float source[3]; unsigned gap; float unit[3]; long double heldX; int mode; };
// Native4BC474/494: both vector pointers are pending through the final raw
// publications. Source and result are distinct cells, then result overwrites source.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void NormalizePosition(EngineSoundController* self, PositionFrame* frame) {
    asm volatile("movl 20(%%esi),%%eax\n\tmovl 52(%%eax),%%eax\n\tmovl 64(%%eax),%%edx\n\t"
                 "flds 68(%%eax)\n\tflds 72(%%eax)\n\tmovl %%edx,64(%%esi)\n\tfxch %%st(1)\n\t"
                 "leal (%%edi),%%edx\n\tfstps 68(%%esi)\n\tpushl %%edx\n\tfstps 72(%%esi)\n\t"
                 "movl 20(%%esi),%%eax\n\tmovl 52(%%eax),%%eax\n\tflds 20(%%eax)\n\t"
                 "movl 16(%%eax),%%ecx\n\tflds 24(%%eax)\n\tfxch %%st(1)\n\tleal 16(%%edi),%%eax\n\t"
                 "fstps 4(%%edi)\n\tpushl %%eax\n\tmovl %%ecx,(%%edi)\n\tfstps 8(%%edi)\n\tcall %P[normalise]\n\t"
                 "movl 16(%%edi),%%ecx\n\tflds 16(%%edi)\n\tmovl 24(%%edi),%%eax\n\tmovl 20(%%edi),%%edx\n\t"
                 "movl %%ecx,(%%edi)\n\tmovl 24(%%esi),%%ecx\n\tmovl %%edx,4(%%edi)\n\tmovl %%eax,8(%%edi)\n\t"
                 "movl 196(%%ecx),%%eax\n\taddl $8,%%esp\n\tmovl %%eax,%[mode]\n\tfstpt %[held]"
        : [mode] "=m"(frame->mode), [held] "=m"(frame->heldX)
        : "S"(self), "D"(frame), [normalise] "i"(&math::NormaliseThree)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native4BC4D3..544: X/Y remain wide through Z rounding. Both triples are
// rounded in Z/X/Y order; the final Z word is moved before X/Y are stored.
void PublishOffset(EngineSoundController* self, PositionFrame* frame) {
    asm volatile("fldt %[x]\n\tcmpl $1,%[mode]\n\tje 1f\n\t"
                 "fmuls %[scale]\n\tflds 20(%%edi)\n\tfmuls %[scale]\n\t"
                 "flds 24(%%edi)\n\tfmuls %[scale]\n\tjmp 2f\n\t"
                 "1: fadd %%st(0),%%st\n\tflds 20(%%edi)\n\tfadd %%st(0),%%st\n\t"
                 "flds 24(%%edi)\n\tfadd %%st(0),%%st\n\t"
                 "2: fstps 24(%%edi)\n\tmovl 24(%%edi),%%ecx\n\tmovl %%ecx,8(%%edi)\n\tfxch %%st(1)\n\tfstps (%%edi)\n\tfstps 4(%%edi)\n\t"
                 "flds (%%edi)\n\tfadds 64(%%esi)\n\tflds 4(%%edi)\n\tfadds 68(%%esi)\n\t"
                 "flds 8(%%edi)\n\tfadds 72(%%esi)\n\tfstps 24(%%edi)\n\t"
                 "movl 24(%%edi),%%ecx\n\tfxch %%st(1)\n\tmovl %%ecx,72(%%esi)\n\t"
                 "fstps 64(%%esi)\n\tfstps 68(%%esi)"
        : : "S"(self), "D"(frame), [x] "m"(frame->heldX), [mode] "m"(frame->mode),
            [scale] "m"(NFS_OBJ(sharedFloat0p2))
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)");
}
}
void EngineSoundController::PublishPosition() {
    auto* self = this; Hold(self);
    self->base.output[2] = At<unsigned short>(At<void*>(self->base.car, 0xd8), 0xa0);
    void* listener = self->sound;
    Slot<PointFn>(listener, 0x3c)(listener, At<unsigned char*>(self->base.owner, 0x34) + 0x10);
    PositionFrame frame;
    NormalizePosition(self, &frame);
    PublishOffset(self, &frame);
}
void EngineSoundController::RunMixerStages(unsigned word) {
    auto* self = this; Hold(self); Hold(word);
    Slot<WordFn>(self, 0x54)(self, word);
    self->UpdateCompression(word);
    Slot<WordFn>(self, 0x34)(self, word);
    Slot<WordFn>(self, 0x38)(self, word);
    Slot<WordFn>(self, 0x3c)(self, word);
    self->UpdateFilter();
    Slot<WordFn>(self, 0x40)(self, word);
}
void EngineSoundController::PublishMixerOutput() {
    void* owner = base.owner;
    void* car = base.car;
    At<unsigned>(At<void*>(owner, 0x34), 0x248) = RawWord(car, 0x74);
}
void EngineSoundController::Update(const volatile unsigned& elapsedWord) {
    auto* self = this; Hold(self);
    // Native aligned frame+0C is an unwritten raw word used only if the second
    // kind read changes to a value other than 1/2. Keep a physical raw cell.
    unsigned residualEvent;
    asm volatile("" : "=m"(residualEvent) : : "memory");
    self->PublishPosition();
    const bool silent = self->IsQuiet();
    unsigned held = elapsedWord; Hold(held); // 4BC586, once after quiet callback.
    self->quiet = silent ? 1 : 0;
    self->RunMixerStages(held);
    self->PublishMixerOutput();
    self->ReportMoment(RawWord(&residualEvent, 0));
}
}  // namespace nfs::audio

#endif
