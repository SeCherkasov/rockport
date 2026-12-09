#include "game/audio/connections/heli_sound_connection_detail.h"
#include "game/sim/packet_dispatch.h"
#include <bit>

namespace nfs::audio {
using namespace heliconnectiondetail;
namespace {
// Materialize a native x87 value before the following visible publication.
inline long double Held(long double value) {
    asm volatile("" : "+t"(value) : : "memory");
    return value;
}
inline long double Root(long double value) {
    asm("fsqrt" : "+t"(value));
    return value;
}
volatile unsigned char& IdleFlag() {
    return *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009120D8));
}
}

struct HeliConnectionUpdate {
    HeliSoundConn* self;
    volatile unsigned* delta;
    unsigned request[3];
    volatile int credit;

    // 4B1A5F: request pointer is pending before the EH credit publication.
    __attribute__((noipa, optimize("no-omit-frame-pointer")))
    unsigned Service() {
        auto* requestAddress = request;
        auto* creditAddress = &credit;
        auto* owner = self;
        auto* service = CodeAt<RequestFn>(0x006e9e40);
        unsigned answer;
        asm volatile("push %[request]\n\tmov %[credit],%%eax\n\tmovl $0,(%%eax)\n\t"
                     "mov %[owner],%%ecx\n\tcall *%[service]"
          : "=a"(answer)
          : [request] "m"(requestAddress), [credit] "m"(creditAddress),
            [owner] "m"(owner), [service] "m"(service)
          : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        return answer;
    }
    static void Body(void* payload) {
        auto& frame = *static_cast<HeliConnectionUpdate*>(payload);
        auto* const self = frame.self;
        if (NFS_OBJ(bss_00911FA8, .field_00) == nullptr || self->reference.scene == nullptr) {
            if (IdleFlag() == 0) IdleFlag() = 1;
            return;
        }
        frame.request[0] = NFS_AT_INT(rdata_00896860);
        frame.request[1] = 0;
        frame.request[2] = 0;
        const auto served = static_cast<unsigned char>(frame.Service());
        if (served == 0) {
            At<unsigned char>(self->state, 0x94) = served;
            frame.credit = -1;
            return;
        }
        IdleFlag() = 0;
        At<unsigned char>(self->state, 0x94) = 1;
        self->CopySceneAndPreviousPosition();
        self->PublishPosition();
        self->DeriveVelocity(*frame.delta);
        self->PublishSpeed();
        frame.credit = -1;
    }
    static void Cleanup(void* payload) {
        auto& frame = *static_cast<HeliConnectionUpdate*>(payload);
        if (frame.credit == 0) {
            frame.credit = -1;
            ::nfs::sim::PacketDispatch::RestoreBaseTable(frame.request[0]);
        }
    }
};

void HeliSoundConn::UpdateState(volatile unsigned& deltaWord) {
    HeliConnectionUpdate frame;
    frame.self = this;
    frame.delta = &deltaWord;
    frame.credit = -1;
    platform::RunWithRuntimeCleanup(HeliConnectionUpdate::Body, HeliConnectionUpdate::Cleanup, &frame);
}

// Matrix's two cdecl words remain pending through the first previous-position
// loads/raw X store. Their cleanup precedes the two rounded Y/Z stores.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void HeliSoundConn::CopySceneAndPreviousPosition() {
    auto* owner = this;
    asm volatile("mov 28(%%esi),%%eax\n\tmov 20(%%esi),%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P[copy]\n\t"
                 "mov 20(%%esi),%%eax\n\tflds 68(%%eax)\n\tmov 64(%%eax),%%edx\n\t"
                 "flds 72(%%eax)\n\tmov %%edx,80(%%eax)\n\tfxch %%st(1)\n\t"
                 "add $8,%%esp\n\tfstps 84(%%eax)\n\tfstps 88(%%eax)"
      : "+S"(owner) : [copy] "i"(&math::CopyMatrix4x4_444fe0)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Raw X and x87 Y/Z transfers have intentionally different NaN transport.
void HeliSoundConn::PublishPosition() {
    const float* const position = reference.position;
    const long double y = Held(position[1]);
    void* const destination = state;
    const long double z = Held(position[2]);
    const unsigned x = Word(position);
    asm volatile("movl %1,64(%0)" : : "r"(destination), "r"(x) : "memory");
    At<float>(destination, 0x44) = static_cast<float>(y);
    At<float>(destination, 0x48) = static_cast<float>(z);
}

void HeliSoundConn::DeriveVelocity(volatile unsigned& deltaWord) {
    void* const differences = state;
    const long double y = Held(At<float>(differences, 0x44));
    const unsigned previousZ = Word(differences, 0x58);
    const long double z = Held(At<float>(differences, 0x48));
    const long double previousY = Held(At<float>(differences, 0x54));
    const long double x = Held(At<float>(differences, 0x40));
    const long double previousX = Held(At<float>(differences, 0x50));
    At<float>(differences, 0x60) = static_cast<float>(x - previousX);
    At<float>(differences, 0x64) = static_cast<float>(y - previousY);
    At<float>(differences, 0x68) = static_cast<float>(z - static_cast<long double>(std::bit_cast<float>(previousZ)));

    void* const velocity = state;
    const long double one = Held(At<float>(reinterpret_cast<void*>(NFS_AT(sharedUnitAndBaseInterface)), 0));
    const unsigned dz = Word(velocity, 0x68);
    const long double inverse = Held(one / static_cast<long double>(std::bit_cast<float>(static_cast<unsigned>(deltaWord))));
    // Native 4B1B1C reuses the actual incoming delta slot for rounded dz.
    deltaWord = dz;
    const long double dy = Held(At<float>(velocity, 0x64));
    At<float>(velocity, 0x60) = static_cast<float>(inverse * At<float>(velocity, 0x60));
    At<float>(velocity, 0x64) = static_cast<float>(dy * inverse);
    At<float>(velocity, 0x68) = static_cast<float>(static_cast<long double>(std::bit_cast<float>(static_cast<unsigned>(deltaWord))) * inverse);
}

void HeliSoundConn::PublishSpeed() {
    const float* const position = reference.position;
    void* const destination = state;
    const long double z = Held(position[2]);
    const long double y = Held(position[1]);
    const long double x = Held(position[0]);
    // All products/additions stay at x87 width; only speed's final FSTP rounds.
    At<float>(destination, 0x70) = static_cast<float>(Root((x * x + y * y) + z * z));
}
}
