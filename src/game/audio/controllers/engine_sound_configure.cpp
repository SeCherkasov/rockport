#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/audio/controllers/engine_sound_detail.h"
#include "game/race/parameters/race_parameters.h"
namespace nfs::math { void NFS_THISCALL Average_Flush(void*, float); }
namespace nfs::audio {
using namespace enginedetail;
namespace {
// Native4B3CF6: zero is pending while the two initial state words are published.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void FlushTorque(EngineSoundController* self) {
    asm volatile("pushl $0\n\tleal 80(%%esi),%%ecx\n\tmovl $150,300(%%esi)\n\t"
                 "movb $0,304(%%esi)\n\tcall %P[flush]"
        : : "S"(self), [flush] "i"(&math::Average_Flush)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void EngineSoundController::Configure() {
    auto* self = this; Hold(self);
    FlushTorque(self);
    self->rpmSamples.Flush(0);
    self->unk_78.Flush(0);
    void* target = self->sound; Hold(target);
    self->previousRpm = 0;
    self->quiet = 0;
    StoreWord(&self->filterLfo, 0, 0u);
    StoreWord(&self->rpmLfo, 0, 0u);
    StoreWord(&self->torqueLfo, 0, 0u);
    self->rpmPhase = 0; self->torquePhase = 0; self->filterPhase = 0;
    self->filter = 0x5dc0;
    Slot<PointFn>(target, 0x38)(target, self->position);
    void* body = At<void*>(self->base.owner, 0x34);
    target = self->sound;
    Slot<PointFn>(target, 0x40)(target, static_cast<unsigned char*>(body) + 0x50);
    body = At<void*>(self->base.owner, 0x34);
    target = self->sound;
    Slot<PointFn>(target, 0x3c)(target, static_cast<unsigned char*>(body) + 0x10);
    void* car = self->base.car;
    unsigned pitch = 0;
    switch (Slot<QueryFn>(car, 0x40)(car)) {
    case 1: pitch = 0x2aaa; break;
    case 2: pitch = 0x5554; break;
    case 3: pitch = 0x7fff; break;
    default: break;
    }
    self->base.output[0] = pitch;
    StoreWord(&self->countdown, 0, 0u);
    void* race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    const void* parameters = race != nullptr ? At<void*>(race, 0x1968) :
        ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())));
    self->rollingStart = parameters != nullptr &&
        static_cast<const ::nfs::race::RaceParameters*>(parameters)->Read<unsigned char>(0xb809d19c) == 0;
}
}  // namespace nfs::audio
