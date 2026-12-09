// Test the complete emitted direct-mode body against speed.exe, with shared
// virtual-call fixtures. The tested body is not recompiled by this harness.
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include "image.h"
#include "core/target.h"
#include "heli_direct_body.h"

namespace {
struct Point { float x, y, z; };
struct Mock {
    void** table;
    unsigned role;
    Point position, velocity, facing, side;
};
struct Event { unsigned tag; unsigned bits[3]; };
struct Trace { Event events[32]; unsigned count; };
Trace trace;
void Record(unsigned tag, const void* payload = nullptr, unsigned bytes = 0) {
    if (trace.count >= 32) { std::puts("переполнение журнала вызовов"); ExitProcess(2); }
    Event& e = trace.events[trace.count++];
    e.tag = tag;
    if (payload) std::memcpy(e.bits, payload, bytes);
}
const float* __attribute__((thiscall)) Position(Mock* m) {
    Record(m->role * 256 + 0x20); return &m->position.x;
}
const float* __attribute__((thiscall)) Velocity(Mock* m) {
    Record(m->role * 256 + 0x24); return &m->velocity.x;
}
void __attribute__((thiscall)) Facing(Mock* m, float* out) {
    Record(m->role * 256 + 0x34); std::memcpy(out, &m->facing, 12);
}
void __attribute__((thiscall)) Side(Mock* m, float* out) {
    Record(m->role * 256 + 0x38); std::memcpy(out, &m->side, 12);
}
void __attribute__((thiscall)) PointCall(Mock* m, Point p) { Record(m->role * 256 + 0x0c, &p, 12); }
void __attribute__((thiscall)) Aim(Mock* m, const float* p) { Record(m->role * 256 + 0x14, p, 12); }
void __attribute__((thiscall)) Steer(Mock* m, const float* p) { Record(m->role * 256 + 0x3c, p, 12); }
void __attribute__((thiscall)) Speed(Mock* m, float v) { Record(m->role * 256 + 0x38, &v, 4); }
void __attribute__((thiscall)) IntCall(Mock* m, int v) { Record(m->role * 256 + 0x2c, &v, 4); }
void __attribute__((thiscall)) Speak(Mock* m) { Record(m->role * 256 + 0xf8); }
template<class T> void Put(unsigned char* p, unsigned at, const T& v) { std::memcpy(p + at, &v, sizeof v); }
void ResetX87(unsigned short cw) { __asm__ volatile("fninit; fldcw %0" : : "m"(cw)); }
using Fn = void __attribute__((thiscall))(void*);

struct Input {
    Point goal, place, velocity, facing, side, swing;
    float speed;
    int mode;
    unsigned speech;
};
struct Result { unsigned char self[0xc0]; Trace calls; };
void Run(Fn* fn, unsigned speechAddress, const Input& in, unsigned short cw, Result& out) {
    void* targetTable[64] = {}, *trackedTable[64] = {}, *cameraTable[64] = {};
    void* throttleTable[64] = {}, *voiceTable[64] = {};
    targetTable[0x20/4] = reinterpret_cast<void*>(&Position);
    trackedTable[0x24/4] = reinterpret_cast<void*>(&Velocity);
    trackedTable[0x34/4] = reinterpret_cast<void*>(&Facing);
    trackedTable[0x38/4] = reinterpret_cast<void*>(&Side);
    cameraTable[0x0c/4] = reinterpret_cast<void*>(&PointCall);
    cameraTable[0x14/4] = reinterpret_cast<void*>(&Aim);
    throttleTable[0x38/4] = reinterpret_cast<void*>(&Speed);
    throttleTable[0x3c/4] = reinterpret_cast<void*>(&Steer);
    throttleTable[0x2c/4] = reinterpret_cast<void*>(&IntCall);
    voiceTable[0xf8/4] = reinterpret_cast<void*>(&Speak);
    Mock target{targetTable, 1, in.goal, {}, {}, {}};
    Mock tracked{trackedTable, 2, {}, in.velocity, in.facing, in.side};
    Mock camera{cameraTable, 3, {}, {}, {}, {}};
    Mock throttle{throttleTable, 4, {}, {}, {}, {}};
    Mock voice{voiceTable, 5, {}, {}, {}, {}};
    unsigned char speech[0xe4] = {};
    Mock* voicePtr = in.speech == 2 ? &voice : nullptr;
    Put(speech, 0xe0, voicePtr);
    *reinterpret_cast<void**>(speechAddress) = in.speech ? speech : nullptr;
    alignas(4) unsigned char self[0xc0];
    std::memset(self, 0xa5, sizeof self);
    Put(self, 0x54, &target); Put(self, 0x80, &tracked);
    Put(self, 0x58, &camera); Put(self, 0x4c, &throttle);
    Put(self, 0x84, in.place); Put(self, 0x90, in.swing);
    Put(self, 0x64, in.speed); Put(self, 0xa4, in.mode);
    trace = {};
    ResetX87(cw);
    fn(self);
    std::memcpy(out.self, self, sizeof self);
    // Fixture pointer addresses may differ between calls; they are not outputs.
    for (unsigned at : {0x4cu, 0x54u, 0x58u, 0x80u}) std::memset(out.self + at, 0, 4);
    out.calls = trace;
    ResetX87(cw);
}
unsigned cases = 0, differences = 0, spoken = 0, mode3 = 0, transitions = 0;
void Check(const Input& in, unsigned short cw) {
    Result a{}, b{};
    Run(reinterpret_cast<Fn*>(0x00412b40u), 0x00993cc8u, in, cw, a);
    Run(reinterpret_cast<Fn*>(kDirectAddress), kDirectSpeechAddress, in, cw, b);
    ++cases;
    if (*reinterpret_cast<const int*>(a.self + 0xa4) == 3) { ++mode3; if (in.mode == 2) ++transitions; }
    for (unsigned i = 0; i < a.calls.count; ++i) if (a.calls.events[i].tag == 0x5f8) ++spoken;
    if (std::memcmp(a.self, b.self, sizeof a.self) || std::memcmp(&a.calls, &b.calls, sizeof a.calls)) {
        ++differences;
        if (differences <= 12) {
            std::printf("РАСХОЖДЕНИЕ case=%u cw=%04x mode=%d speech=%u\n", cases, cw, in.mode, in.speech);
            for (unsigned at = 0; at < sizeof a.self; at += 4) {
                unsigned x, y; std::memcpy(&x, a.self+at, 4); std::memcpy(&y, b.self+at, 4);
                if (x != y) std::printf("  self+%02x: оригинал=%08x direct=%08x\n", at, x, y);
            }
            if (std::memcmp(&a.calls, &b.calls, sizeof a.calls)) {
                std::printf("  вызовов оригинал=%u direct=%u\n", a.calls.count, b.calls.count);
                for (unsigned i=0; i<a.calls.count && i<b.calls.count; ++i)
                    if (std::memcmp(&a.calls.events[i], &b.calls.events[i], sizeof(Event)))
                        std::printf("  event %u tag=%x/%x bits=%08x,%08x,%08x / %08x,%08x,%08x\n",i,
                            a.calls.events[i].tag,b.calls.events[i].tag,
                            a.calls.events[i].bits[0],a.calls.events[i].bits[1],a.calls.events[i].bits[2],
                            b.calls.events[i].bits[0],b.calls.events[i].bits[1],b.calls.events[i].bits[2]);
            }
        }
    }
}
}
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 2) return 2;
    if (const char* why = nfs::diff::MapImage(argv[1])) { std::printf("MapImage: %s\n", why); return 2; }
    const unsigned char root[] = {0xd9,0x44,0x24,0x04,0xd9,0xfa,0xc3};
    if (std::memcmp(reinterpret_cast<const void*>(kDirectRootAddress), root, sizeof root)) {
        std::puts("не подтверждено машинное тело зависимости fsqrt"); return 2;
    }
    if (const char* why = nfs::diff::InstallDirectSpans(kDirectSpans, std::size(kDirectSpans))) {
        std::puts(why); return 2;
    }
    std::printf("Полное тело SkidHit: прямые метки, %08x, view SHA256 %s\n", kDirectAddress, kDirectViewHash);
    Input base{{3.125f, 2.25f, -1.75f},{1.25f,-0.375f,0.625f},
               {0.15625f,-0.3125f,0.6875f},{0.5f,-0.25f,0.75f},{-0.75f,0.25f,0.5f},
               {0.8125f,-0.4375f,0.34375f},1.375f,2,0};
    const unsigned values[] = {0,0x80000000u,0x3f800000u,0xbf800000u,0x00000001u,
        0x7f800000u,0xff800000u,0x7fc00000u,0x7f800001u,0x3f800001u,0x3f7fffffu,
        0x60ad78ecu,0xe0ad78ecu,0x3eaaaaabu,0xbeaaaaabu};
    for (unsigned short cw : {static_cast<unsigned short>(0x027f),static_cast<unsigned short>(0x037f)})
      for (int mode : {0,2,3}) for (unsigned speech=0;speech<3;++speech) {
        Input input=base; input.mode=mode; input.speech=speech; Check(input,cw);
        for (unsigned bits:values) for (unsigned field=0;field<19;++field) {
            input=base; input.mode=mode;input.speech=speech;
            // Input begins with six consecutive Points and then speed.
            std::memcpy(reinterpret_cast<unsigned char*>(&input)+field*4,&bits,4);
            Check(input,cw);
        }
        // Each varied quantity is the actual operand of an original threshold:
        // dy/speed=2, ahead=0, spread=144/1600, |across|=1.9, ground root=4.
        for (unsigned gate=0;gate<8;++gate) {
            const float boundary = gate < 2 ? 2.0f : gate == 2 ? 0.0f :
                gate == 3 ? 12.0f : gate == 4 ? 40.0f :
                gate < 7 ? *reinterpret_cast<const float*>(0x00891070u) : 10.0f;
            for (float v : {std::nextafter(boundary,-INFINITY),boundary,std::nextafter(boundary,INFINITY)}) {
                input=base;input.mode=mode;input.speech=speech;
                input.place={0,0,0};input.goal={6,0,0};input.velocity={0,0,0};
                input.facing={0,0,1};input.side={1,0,0};
                if (gate==0) input.goal.y=v;
                if (gate==1) input.speed=v;
                if (gate==2) { input.goal={1,0,0};input.facing={v,0,0}; }
                if (gate==3 || gate==4) { input.goal={v,0,0};input.facing={gate==3?-1.0f:1.0f,0,0}; }
                if (gate==5 || gate==6) {
                    input.goal.x=gate==5?v:-v;
                    input.velocity.x=(input.goal.x-(gate==5?6.0f:-6.0f)) /
                        *reinterpret_cast<const float*>(0x0089064cu);
                }
                if (gate==7) input.goal.x=v;
                Check(input,cw);
            }
        }
        // Finite random fractions across separated exponents exercise the
        // float stores lost when the direct-data optimizer folds x87 values.
        unsigned rng=0x412b40u;
        for (unsigned sample=0;sample<1000;++sample) {
            input=base;input.mode=mode;input.speech=speech;
            for (unsigned field=0;field<19;++field) {
                rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5;
                unsigned bits=(rng&0x807fffffu)|((107u+(rng%41u))<<23);
                std::memcpy(reinterpret_cast<unsigned char*>(&input)+field*4,&bits,4);
            }
            Check(input,cw);
        }
      }
    std::printf("случаев=%u, mode3=%u, переходов 2->3=%u, speech=%u, расхождений=%u\n",cases,mode3,transitions,spoken,differences);
    return differences ? 1 : 0;
}
