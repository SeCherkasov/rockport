#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/init/original_data/owned_record_names.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/message/events/arena_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/nis/sequence_names.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/init/events/race_nis_event.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/message/events/arena.h"
#include "game/sim/registered_interface.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/clock.h"
#include "game/sim/object_index_lifetime.h"
#include "game/sim/creation_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { int NFS_THISCALL Check_469120(const void*); }
namespace nfs::str {
int CompareNoCase(const char*, const char*);
int Format(char*, const char*, ...);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::init {
namespace {
template<class T> T Read(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(static_cast<const unsigned char*>(p) + offset);
}
template<class T> T Global(unsigned address) { return Read<T>(reinterpret_cast<const void*>(address)); }
unsigned Address(const volatile void* p) { return reinterpret_cast<unsigned>(const_cast<const void*>(p)); }
const volatile float& FloatAt(unsigned p) { return *reinterpret_cast<const volatile float*>(p); }
using Get = void* NFS_THISCALL(void*);
using Test = unsigned char NFS_THISCALL(void*);
using Int = int NFS_THISCALL(void*);
using Out = void NFS_THISCALL(void*, void*);
using Word = void NFS_THISCALL(void*, unsigned);
using Start = void NFS_THISCALL(void*, const void*, unsigned);
using Load = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
using Void = void NFS_THISCALL(void*);
using AddCar = void NFS_THISCALL(void*, unsigned, void*);
template<class Fn> Fn* HeldSlot(void* table, unsigned offset) { return Read<Fn*>(table, offset); }
template<class Fn> Fn* Slot(void* p, unsigned offset) { return HeldSlot<Fn>(Read<void*>(p), offset); }
unsigned ListBegin() {
    return Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
}
unsigned ListCount() {
    return Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
}

// Consume the accepted clock's live ST0, without a new float publication.
__attribute__((naked, noipa)) bool RejectRecentMoment() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "call %P[clock]\n\tfsubs %[last]\n\tfcomps %[two]\n\tfnstsw %%ax\n\t"
        "test $0x41,%%ah\n\tsetz %%al\n\tmovzbl %%al,%%eax\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [clock] "i"(&sim::SimulationClock::ElapsedSeconds),
            [last] "m"(FloatAt(NFS_AT(data_0090D9D4))), [two] "m"(FloatAt(NFS_AT(earlySharedFloatTwo))));
}

// The final destination word is published after both distance arguments.
// Native FSTP is into the reused 10h local, before the next virtual callback.
__attribute__((naked, noipa)) void StoreMomentDistance(volatile unsigned*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tlea 0x1c(%%edx),%%ecx\n\tpush %%ecx\n\t"
        "lea 0x28(%%edx),%%ecx\n\tpush %%ecx\n\tmov 12(%%ebp),%%ecx\n\tmov %%ecx,0x24(%%edx)\n\t"
        "call " NFS_ASM_CODE(4260128) "\n\tmov 8(%%ebp),%%edx\n\tfstps 0x10(%%edx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : :);
}
// Native loads the default limit before the body table read, then discards
// that live value before the body's output callback.
__attribute__((naked, noipa)) void PrepareDirectionalBasis(void*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "flds %[limit]\n\tmov 8(%%ebp),%%eax\n\tmov (%%eax),%%edx\n\tfstp %%st(0)\n\t"
        "mov 12(%%ebp),%%ecx\n\tlea 0x44(%%ecx),%%ecx\n\tpush %%ecx\n\t"
        "mov %%eax,%%ecx\n\tcall *0x34(%%edx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [limit] "m"(FloatAt(NFS_AT(sharedFloat80))));
}
// Return only the consumed relation. JNP is odd parity: ordered strict less.
__attribute__((naked, noipa)) bool WithinDefaultLimit(const volatile unsigned*) {
    asm volatile("mov 4(%%esp),%%edx\n\tflds %[limit]\n\tflds 0x10(%%edx)\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "test $5,%%ah\n\tsetnp %%al\n\tmovzbl %%al,%%eax\n\tret\n\t"
        : : [limit] "m"(FloatAt(NFS_AT(sharedFloat80))));
}
__attribute__((naked, noipa)) bool WithinDirectionalLimit(const volatile unsigned*) {
    asm volatile(
        "mov 4(%%esp),%%edx\n\t"
        "flds 0x40(%%edx)\n\tfmuls 0x4c(%%edx)\n\t"
        "flds 0x3c(%%edx)\n\tfmuls 0x48(%%edx)\n\tfaddp %%st,%%st(1)\n\t"
        "flds 0x38(%%edx)\n\tfmuls 0x44(%%edx)\n\tfaddp %%st,%%st(1)\n\t"
        "fadds %[one]\n\tfmuls %[thirty]\n\tfadds %[twenty]\n\t"
        "flds 0x10(%%edx)\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "test $5,%%ah\n\tsetnp %%al\n\tmovzbl %%al,%%eax\n\tret\n\t"
        : : [one] "m"(FloatAt(NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, unity)))),
            [thirty] "m"(FloatAt(NFS_AT(sharedFloatThirty))),
            [twenty] "m"(FloatAt(NFS_AT(sharedFloat20))));
}

// CreationRegistry's accepted four formal words also transport an untouched
// fifth physical context word. Its contents come from the native scratch.
__attribute__((naked, noipa)) void* CreateActivityPacket(const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tpush 16(%%edx)\n\tpush 12(%%edx)\n\t"
        "push 8(%%edx)\n\tpush 4(%%edx)\n\tpush (%%edx)\n\tcall %P[create]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [create] "i"(&sim::CreationRegistry::CreateActivity));
}

// Preserve the source read / PUSH interleaving of MakeEvent's seven words.
__attribute__((naked, noipa)) RaceNISEvent* ConstructFromMessage(RaceNISEvent*, const void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\t"
        "mov 0x1c(%%eax),%%edx\n\tpush %%edx\n\tmov 0x18(%%eax),%%edx\n\tpush %%edx\n\t"
        "mov 0x14(%%eax),%%edx\n\tpush %%edx\n\tmov 0x10(%%eax),%%edx\n\tpush %%edx\n\t"
        "mov 0xc(%%eax),%%edx\n\tpush %%edx\n\tmov 8(%%eax),%%edx\n\tmov 4(%%eax),%%eax\n\t"
        "push %%edx\n\tpush %%eax\n\tcall %P[construct]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [construct] "i"(&RaceNISEvent::ConstructEntry));
}

// atan2's live ST0 is subtracted from one, then published exactly once as
// F32. The native pre-movie and table reads precede that FSTP publication.
__attribute__((naked, noipa)) void HeadingAndPreMovie(void*, RaceNISEvent*, volatile unsigned*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push 24(%%ebp)\n\tpush 20(%%ebp)\n\tcall " NFS_ASM_CODE(6075856) "\n\tfsubrs %[one]\n\t"
        "mov 12(%%ebp),%%edx\n\tmov 0x1c(%%edx),%%ecx\n\tmov 8(%%ebp),%%edx\n\tmov (%%edx),%%eax\n\t"
        "add $8,%%esp\n\tmov 16(%%ebp),%%edx\n\tfstps 0x10(%%edx)\n\t"
        "sub $4,%%esp\n\tpush %%ecx\n\tmov 8(%%ebp),%%ecx\n\tcall *0x1c(%%eax)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [one] "m"(FloatAt(NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, unity)))));
}
}

// The eight lower words model the four pending CopyText packets. Native later
// reuses these cells for CreateActivity; its last context word is not zeroed.
struct RaceNISEvent::Frame {
    volatile unsigned outgoing[8]; // E-C8 .. E-AC
    volatile unsigned local[42];   // E-A8 .. E-4
};
struct RaceNISEvent::Construction {
    RaceNISEvent* self;
    Frame* frame;
    volatile unsigned* actual;
    bool completed;
};
struct RaceNISEvent::Making {
    volatile unsigned* frame;
    void* const volatile* actual;
    RaceNISEvent* reply;
    bool completed;
};

void RaceNISEvent::CopyEventData(Construction& w) {
    auto& f = *w.frame;
    RaceNISEvent* const self = w.self;
    f.local[0x34 / 4] = Address(self);
    self->charge = 0x30;
    const unsigned sceneWord = w.actual[1];
    const unsigned markerWord = w.actual[0];
    f.outgoing[7] = sceneWord;
    f.outgoing[6] = Address(self);
    f.local[0xa4 / 4] = 0; // Native arm after the first two outgoing words.
    self->vtable = NFS_AT(playRaceNisEventBaseTable);
    self->marker = reinterpret_cast<void*>(markerWord);
    char* text = message::EventArena::CopyText(self, reinterpret_cast<const char*>(sceneWord));
    const unsigned typeWord = w.actual[2];
    f.outgoing[5] = typeWord;
    f.outgoing[4] = Address(self);
    self->scene = text;
    text = message::EventArena::CopyText(self, reinterpret_cast<const char*>(typeWord));
    const unsigned pre = w.actual[5];
    const unsigned track = w.actual[4];
    self->sceneType = text;
    const unsigned player = w.actual[3];
    f.outgoing[3] = pre;
    f.outgoing[2] = Address(self);
    self->player = player;
    self->track = track;
    text = message::EventArena::CopyText(self, reinterpret_cast<const char*>(pre));
    self->preMovie = text;
    const unsigned post = w.actual[6];
    f.outgoing[1] = post;
    f.outgoing[0] = Address(self);
    self->postMovie = message::EventArena::CopyText(self, reinterpret_cast<const char*>(post));
}

bool RaceNISEvent::MomentAllowed(Construction& w) {
    if (Global<unsigned char>(NFS_AT(data_0090D9D8)) != 0) return true;
    void* const game = Global<void*>(NFS_AT(bss_0091CF90, __builtin_offsetof(::nfs::copy::Bss_0091CF90, field_00)));
    if (Read<unsigned char>(Read<void*>(game, 0x10), 0x47) == 0) return false;
    if (static_cast<unsigned char>(frontend::Check_469120(game)) != 0) return false;
    if (::nfs::camera::CurrentDriveCameraState().secondaryBlendActive != 0) return false;
    void* const race = Read<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (race != nullptr && static_cast<unsigned char>(
            static_cast<const ::nfs::race::RaceParameters*>(race)->ReadFlag(0x2b1f54f6u, 7u)) == 0) return false;
    if (RejectRecentMoment()) return false;
    void* const record = sim::SimulationObjectIndexSlots::FirstObject(1u);
    if (record == nullptr) return false;
    if (void* const first = Slot<Get>(record, 0xac)(record)) {
        if (void* const second = Slot<Get>(first, 0xa0)(first)) {
            if (Slot<Test>(second, 0x74)(second) != 0) return false;
        }
    }
    void* const car = Slot<Get>(record, 4)(record);
    return car != nullptr && NearbyMoment(w, car);
}

bool RaceNISEvent::NearbyMoment(Construction& w, void* player) {
    auto* const f = w.frame->local;
    unsigned begin = ListBegin();
    unsigned cursor = begin;
    const unsigned count = ListCount();
    f[0x18 / 4] = cursor;
    if (cursor == begin + count * 4u) return false;
    for (;;) {
        void* const entry = Read<void*>(reinterpret_cast<void*>(cursor));
        if (entry != nullptr) {
            bool usable = Slot<Test>(entry, 0x88)(entry) != 0;
            if (usable) {
                void* const type = Slot<Get>(entry, 0x44)(entry);
                const unsigned key = Read<unsigned>(type);
                usable = key == Global<unsigned>(NFS_AT(bss_0092C52C));
            }
            if (usable) {
                usable = sim::RegisteredInterface::FindNative<
                    sim::RegisteredInterface::Kind::VehicleAI>(entry,
                        reinterpret_cast<void**>(const_cast<unsigned*>(&f[0x14 / 4]))) != 0;
            }
            if (usable) {
                void* const ai = reinterpret_cast<void*>(f[0x14 / 4]);
                void* const holder = Slot<Get>(ai, 0x64)(ai);
                if (holder == nullptr || Read<unsigned char>(holder, 0x2c) == 0) usable = false;
                else {
                    void* const other = Read<void*>(holder, 0x1c);
                    if (other == nullptr) usable = false;
                    else {
                        const int mine = Slot<Int>(player, 0x70)(player);
                        void* const otherTable = Read<void*>(other);
                        f[0x10 / 4] = static_cast<unsigned>(mine);
                        const int theirs = HeldSlot<Int>(otherTable, 0x70)(other);
                        usable = static_cast<unsigned>(theirs) == f[0x10 / 4];
                    }
                }
            }
            if (usable) {
                void* source = Slot<Get>(player, 0x60)(player);
                const unsigned x = Read<unsigned>(source);
                const unsigned y = Read<unsigned>(source, 4);
                const unsigned z = Read<unsigned>(source, 8);
                f[0x28 / 4] = x;
                f[0x2c / 4] = y;
                void* const entryTable = Read<void*>(entry);
                f[0x30 / 4] = z;
                source = HeldSlot<Get>(entryTable, 0xc)(entry);
                const unsigned tx = Read<unsigned>(source);
                const unsigned ty = Read<unsigned>(source, 4);
                const unsigned tz = Read<unsigned>(source, 8);
                f[0x1c / 4] = tx;
                f[0x20 / 4] = ty;
                StoreMomentDistance(f, tz);
                void* const body = Slot<Get>(player, 0x54)(player);
                if (body == nullptr) {
                    if (WithinDefaultLimit(f)) return true;
                } else {
                    PrepareDirectionalBasis(body, f);
                    using Direction = void*(const void*, const void*, void*);
                    CodeAt<Direction>(0x00410070u)(
                        const_cast<unsigned*>(&f[0x1c / 4]), const_cast<unsigned*>(&f[0x28 / 4]),
                        const_cast<unsigned*>(&f[0x38 / 4]));
                    if (WithinDirectionalLimit(f)) return true;
                }
            }
            // Null entries skip this refresh in native; count is always fresh.
            begin = ListBegin();
            cursor = f[0x18 / 4];
        }
        const unsigned freshCount = ListCount();
        cursor += 4;
        f[0x18 / 4] = cursor;
        if (cursor == begin + freshCount * 4u) return false;
    }
}

bool RaceNISEvent::SelectSceneKind(Construction& w) {
    RaceNISEvent* const self = w.self;
    auto* const f = w.frame->local;
    const char* const firstType = self->sceneType;
    f[0x14 / 4] = 0;
    if (str::CompareNoCase(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D90)), firstType) == 0) {
        f[0x14 / 4] = 2;
    } else if (str::CompareNoCase(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D88)), self->sceneType) == 0) {
        f[0x14 / 4] = 1;
    } else if (str::CompareNoCase(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D80)), self->sceneType) == 0) {
        if (!MomentAllowed(w)) return false;
        f[0x14 / 4] = 4;
    } else if (str::CompareNoCase(reinterpret_cast<const char*>(NFS_AT(introEventToken)), self->sceneType) == 0) {
        f[0x14 / 4] = 0;
    } else if (self->sceneType != nullptr) return false;
    return true;
}

void RaceNISEvent::AttachPlayerCars(Construction& w, void* nis) {
    auto& frame = *w.frame;
    auto* const f = frame.local;
    const int count = Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u)));
    f[0x18 / 4] = static_cast<unsigned>(count < 8 ? count : 8);
    void* vehicle = sim::SimulationObjectIndexSlots::FirstObject(6u);
    if (static_cast<int>(f[0x18 / 4]) <= 0) return;
    int index = 0;
    do {
        const int next = index + 1;
        char* const name = reinterpret_cast<char*>(const_cast<unsigned*>(&f[0x44 / 4]));
        str::Format(name, nis::kNumberedActorNames->carFormat, next);
        frame.outgoing[7] = Address(vehicle);
        f[0x10 / 4] = Address(&frame.outgoing[6]);
        const unsigned channel = HashString(name);
        frame.outgoing[6] = channel;
        Slot<AddCar>(nis, 4)(nis, channel, reinterpret_cast<void*>(frame.outgoing[7]));
        using Next = void* NFS_THISCALL(void*, unsigned);
        vehicle = CodeAt<Next>(0x004790e0u)(reinterpret_cast<void*>(Address(vehicle) + 8), 6);
        index = next;
    } while (index < static_cast<int>(f[0x18 / 4]));
    w.self = reinterpret_cast<RaceNISEvent*>(f[0x34 / 4]);
}

void RaceNISEvent::SetStartAndMovies(Construction& w, void* nis) {
    auto* const f = w.frame->local;
    const unsigned y = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    const unsigned z = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    unsigned hx = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    f[0x20 / 4] = y;
    f[0x2c / 4] = y;
    void* const marker = w.self->marker;
    f[0x30 / 4] = z;
    f[0x1c / 4] = hx;
    f[0x24 / 4] = z;
    f[0x30 / 4] = 0x3f800000u;
    unsigned hz;
    if (marker != nullptr) {
        const unsigned px = Read<unsigned>(marker, 0x28);
        f[0x1c / 4] = px;
        const unsigned py = Read<unsigned>(marker, 0x2c);
        f[0x20 / 4] = py;
        const unsigned pz = Read<unsigned>(marker, 0x30);
        f[0x24 / 4] = pz;
        hx = Read<unsigned>(marker, 0x34);
        const unsigned hy = Read<unsigned>(marker, 0x38);
        hz = Read<unsigned>(marker, 0x3c);
        f[0x2c / 4] = hy;
    } else {
        void* const record = sim::SimulationObjectIndexSlots::FirstObject(1u);
        void* car = nullptr;
        if (record != nullptr) car = Slot<Get>(record, 4)(record);
        if (car != nullptr) {
            Slot<Out>(car, 0x64)(car, const_cast<unsigned*>(&f[0x5c / 4]));
            const unsigned px = f[0x8c / 4];
            const unsigned py = f[0x90 / 4];
            const unsigned pz = f[0x94 / 4];
            hx = f[0x5c / 4];
            f[0x1c / 4] = px;
            const unsigned hy = f[0x60 / 4];
            f[0x20 / 4] = py;
            hz = f[0x64 / 4];
            f[0x24 / 4] = pz;
            f[0x2c / 4] = hy;
        } else hz = f[0x30 / 4];
    }
    HeadingAndPreMovie(nis, w.self, f, hx, hz);
    const unsigned post = Address(w.self->postMovie);
    Slot<Word>(nis, 0x20)(nis, post);
    const unsigned heading = f[0x10 / 4];
    Slot<Start>(nis, 0xc)(nis, const_cast<unsigned*>(&f[0x1c / 4]), heading);
}

void RaceNISEvent::Launch(Construction& w) {
    const char* const scene = w.self->scene;
    if (scene == nullptr) return;
    using Length = int(const char*);
    if (CodeAt<Length>(0x00460c50u)(scene) == 0) return;
    if (Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0) return;
    if (!SelectSceneKind(w)) return;
    camera::ICEManager::SetPlaybackNamesEntry(
        reinterpret_cast<camera::ICEManager*>(NFS_AT(iceManagerStorage)),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    auto& frame = *w.frame;
    frame.local[0x10 / 4] = Address(&frame.outgoing[4]);
    frame.outgoing[4] = 0;
    frame.outgoing[5] = 0;
    frame.local[0x10 / 4] = Address(&frame.outgoing[3]);
    frame.outgoing[6] = 0;
    // 6412B2 pushes the cleared playback token at the physical context cell.
    frame.outgoing[7] = NFS_AT(sharedZeroSentinel);
    const unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_00893AD0)));
    frame.outgoing[3] = key;
    void* const handler = CreateActivityPacket(&frame.outgoing[3]);
    if (handler == nullptr) return;
    void* const holder = Read<void*>(handler, 4);
    void* const nis = stl::SortedFindValue8(holder, CodeAddress(0x00445660u));
    if (nis == nullptr) return;
    if (frame.local[0x14 / 4] != 4) AttachPlayerCars(w, nis);
    SetStartAndMovies(w, nis);
    const unsigned track = w.self->track;
    const unsigned sceneWord = Address(w.self->scene);
    void* const table = Read<void*>(nis);
    const unsigned kind = frame.local[0x14 / 4];
    HeldSlot<Load>(table, 0x28)(nis, kind, sceneWord, track, 1);
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) return;
    void* const list = Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    void* const listener = Read<void*>(list);
    if (listener != nullptr && Slot<Test>(listener, 0x40)(listener) != 0)
        Slot<Void>(listener, 0x50)(listener);
}

void RaceNISEvent::RunConstruction(void* payload) {
    auto& w = *static_cast<Construction*>(payload);
    CopyEventData(w);
    Launch(w);
    w.completed = true; // Native credit stays 0 on normal exits.
}
void RaceNISEvent::UnwindConstruction(void* payload) {
    auto& w = *static_cast<Construction*>(payload);
    if (w.completed || w.frame->local[0xa4 / 4] != 0) return;
    w.frame->local[0xa4 / 4] = ~0u;
    using Base = void NFS_THISCALL(void*);
    CodeAt<Base>(0x0061fef0u)(reinterpret_cast<void*>(w.frame->local[0x34 / 4]));
}
RaceNISEvent* RaceNISEvent::ConstructIncoming(RaceNISEvent* self, Frame* frame, volatile unsigned* actual) {
    static_assert(sizeof(Frame) == 0xc8);
    Construction w{self, frame, actual, false};
    platform::RunWithRuntimeCleanup(RunConstruction, UnwindConstruction, &w);
    return w.self;
}
RaceNISEvent* RaceNISEvent::Construct(void* marker, const char* scene, const char* type,
        unsigned player, unsigned track, const char* pre, const char* post) {
    return ConstructEntry(this, marker, scene, type, player, track, pre, post);
}
RaceNISEvent* NFS_THISCALL RaceNISEvent::ConstructEntry(RaceNISEvent*, void*, const char*, const char*, unsigned, unsigned, const char*, const char*) {
    asm volatile(
        "sub $0x98,%%esp\n\t.cfi_adjust_cfa_offset 0x98\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-160\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-164\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-168\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-172\n\t"
        "movl $-1,0xa4(%%esp)\n\tsub $0x20,%%esp\n\t.cfi_adjust_cfa_offset 0x20\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tlea 0xd0(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[construct]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,204\n\t"
        "add $0x20,%%esp\n\t.cfi_adjust_cfa_offset -0x20\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $0x98,%%esp\n\t.cfi_adjust_cfa_offset -0x98\n\tret $0x1c\n\t"
        : : [construct] "i"(&RaceNISEvent::ConstructIncoming));
}

void RaceNISEvent::RunMake(void* payload) {
    auto& w = *static_cast<Making*>(payload);
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    const unsigned next = address + 0x30u;
    *reinterpret_cast<volatile unsigned*>(::nfs::message::EventArenaCursorAddress()) = next;
    w.frame[0] = address;
    w.frame[3] = 0;
    if (address == 0) w.reply = reinterpret_cast<RaceNISEvent*>(next);
    else {
        const void* const source = *w.actual;
        w.reply = ConstructFromMessage(reinterpret_cast<RaceNISEvent*>(address), source);
    }
    w.completed = true;
}
void RaceNISEvent::UnwindMake(void* payload) {
    auto& w = *static_cast<Making*>(payload);
    if (w.completed || w.frame[3] != 0) return;
    w.frame[3] = ~0u;
    using ReleaseRecord = void(void*, unsigned);
    CodeAt<ReleaseRecord>(0x00627420u)(reinterpret_cast<void*>(w.frame[0]), 0x24u);
}
RaceNISEvent* RaceNISEvent::MakeIncoming(volatile unsigned* frame, void* const volatile* actual) {
    Making w{frame, actual, nullptr, false};
    platform::RunWithRuntimeCleanup(RunMake, UnwindMake, &w);
    return w.reply;
}
RaceNISEvent* RaceNISEvent::Make(void* payload) { return MakeEntry(payload); }
RaceNISEvent* RaceNISEvent::MakeEntry(void*) {
    asm volatile(
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tmovl $-1,12(%%esp)\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 24(%%ebp),%%eax\n\tpush %%eax\n\tlea 4(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[make]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret\n\t"
        : : [make] "i"(&RaceNISEvent::MakeIncoming));
}
}
NFS_BIND_CODE(0x00640f00, nfs::init::RaceNISEvent::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00640f00, nfs::init::RaceNISEvent::ConstructEntry);
NFS_BIND_CODE(0x00641520, nfs::init::RaceNISEvent::MakeEntry);
NFS_DIAGNOSTIC_CODE(0x00641520, nfs::init::RaceNISEvent::MakeEntry);
