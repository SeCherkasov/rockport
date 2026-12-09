#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/garage/selection_timing.h"
#include "game/frontend/screens/garage_screen.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/manager/manager.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_50de20(void* self);
int NFS_THISCALL HasValue_466bf0(const void* self);
// These accepted providers retain their existing bodies and ABI.
int IndexOfBit_572ff0(unsigned mask);
void Dispatch_56c5b0();
void NFS_THISCALL HandleMenuEvent_7ad490(void* self, unsigned key, unsigned, unsigned, unsigned);
void NFS_THISCALL PostSlotMessage_7a38a0(void* self);
void NFS_THISCALL Publish_7a3ec0(void* self);
void NFS_THISCALL SubtractClamped_56d7a0(void* self, unsigned amount);
void* FieldOfNamed_591e90(const char* name);
void* NFS_THISCALL CarRecord_7a1990(void* self, int player, unsigned handle);
void* NFS_THISCALL cFrontendDatabase_GetPlayerCarStable(void* self, int index);
}  // namespace nfs::frontend
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13
namespace nfs::sweep51 {
void NFS_THISCALL Notify_7a3a10(void* self);
}  // namespace nfs::sweep51

namespace nfs::frontend::garage_selection_detail {
template<class T>
volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
template<class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Database() {
    return Global<void*>(NFS_AT(bss_0091CF90));
}
inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}
inline const char* Package(GarageScreen* self) {
    return static_cast<volatile GarageScreen*>(self)->base.packageName;
}
inline bool Bit(unsigned word, unsigned bit) {
    return (word & (1u << bit)) != 0;
}
inline unsigned char* Field(void* object, unsigned offset) {
    return static_cast<unsigned char*>(object) + offset;
}
inline unsigned char PlayerByte(void* database, int player, unsigned offset) {
    return At<unsigned char>(At<void*>(database, 0x10),
                             static_cast<unsigned>(player) * 20u + offset);
}
inline long double Elapsed(unsigned tick) {
    const unsigned now = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    return SelectionElapsed(now, tick, Global<float>(NFS_AT(sharedQuarterMillisecond)));
}
inline const char* DialogStyle() {
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}
using MapJoyFn = int(unsigned param);
using SetPortFn = void NFS_THISCALL(void* database, int player,
    int port);
using CheckFn = bool NFS_THISCALL(void* database);
using SwitchFn = void NFS_THISCALL(void* engine, const void* package,
    unsigned a, unsigned b, unsigned c);
using MessageFn = void NFS_THISCALL(void* engine, unsigned message,
    void* screen, unsigned zero);
using FindFn = void*(const char* name);
using ShowFn = void NFS_THISCALL(void* garage, unsigned value);
using PriceFn = unsigned NFS_THISCALL(void* car);
using StableFn = void* NFS_THISCALL(void* database, int player);
using RecordFn = void* NFS_THISCALL(void* cars, unsigned handle);
using OneFn = void(void* screen, const char* style, unsigned kind,
    unsigned a, unsigned b, unsigned c);
using ShortFn = void(void* screen, const char* style, unsigned kind,
    unsigned a);
using TwoFn = void(void* screen, const char* style, unsigned kind,
    unsigned a, unsigned b, unsigned c, unsigned d,
    unsigned e, unsigned f, unsigned g);
using TwoTextFn = void(void* screen, const char* style, unsigned kind,
    unsigned a, unsigned b, unsigned c, unsigned d,
    unsigned e, unsigned f, const char* text);
using ThreeFn = void(void* screen, const char* style, unsigned kind,
    unsigned a, unsigned b, unsigned c, unsigned d,
    unsigned e, unsigned f, unsigned g, unsigned h,
    unsigned i);
using PlainFn = void NFS_THISCALL(void* self);
using DeleteFn = void NFS_THISCALL(void* stable, unsigned handle,
    int one);
using PayFn = void NFS_THISCALL(void* wallet, unsigned amount);
using RoamFn = void();
using PopupFn = void(void* screen, void* owner, unsigned kind,
    unsigned a, unsigned b, unsigned c, unsigned d);
using ReadyFn = bool NFS_THISCALL(void* object);
using OwnedFn = bool NFS_THISCALL(void* self, unsigned handle);
using CarFn = void* NFS_THISCALL(void* database, int player,
    unsigned handle);
using EntryFn = unsigned char* NFS_THISCALL(void* database, int index);
using PrintFn = int(char* out, int size, const char* format, ...);

} // namespace nfs::frontend::garage_selection_detail
