#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/camera/movers/damped_pose_camera_mover.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/original.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL ApplyToggle_644060(void* self, unsigned char wanted);
void PublishField_515c00(void* field, unsigned value);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
void NFS_THISCALL GatherPassFlags_7a9090(void* self, const char* name);
}  // namespace nfs::str
namespace nfs::sweep38 {
}  // namespace nfs::sweep38



// 0x007BEED0, 688 bytes, thiscall, `ret 0x10` -- four stack words and `this`
// in ecx (`mov esi,ecx` at 0x007BEEF0). It answers `this`. One caller:
// 0x007BF180.
//
// The MSVC exception frame is not reproduced: `push 0xffffffff; push 0x8838E0;
// mov eax,fs:0` at 0x007BEED0. Its state word lives at E-4 and is written nine
// times as a byte -- 0 at 0x007BEF36, then 1, 0, 2, 0, 3, 0, 4, 0 at
// 0x007BEF6D, 0x007BEF8F, 0x007BF042, 0x007BF08D, 0x007BF0BE, 0x007BF0DA,
// 0x007BF0EF and 0x007BF10C -- one pair per object the constructor takes
// responsibility for. The module is built with -fno-exceptions.
//
// The frame, resolved mechanically. Let E be esp at entry. The three exception
// words bring esp to E-0xC, `sub esp,0x24` to E-0x30 and the four register
// pushes to E-0x40, which is F. The epilogue reads the exception link back at
// [esp+0x34] = E-0xC, which is what fixes F. Then:
//
//   F+0x10 -- a copy of `this` for the unwind funclet, dead here
//   F+0x14 -- a 0x20-byte text buffer, and it fills the locals exactly:
//             F+0x14 + 0x20 = F+0x34, where the exception words begin
//   F+0x3c -- the exception state word
//   F+0x44 -- the first argument's slot, reused three times as the "object
//             under construction" local (0x007BEF67, 0x007BF0B8, 0x007BF0E9),
//             which is the same unwind bookkeeping and equally dead here
//   F+0x44, F+0x48, F+0x4c, F+0x50 -- the four arguments
//
// The body is the garage main screen's constructor. It chains to 0x00586290
// with the first argument, stamps vtable 0x008B74F4 and the fields, then
// builds four owned objects: a 0x28C-byte one out of gFastMem named
// "GarageMainScreen", a 0x590-byte and a 0x140-byte one out of the general
// heap, and the pass-flag set at +0x38 for "BACKDROP". A failed allocation is
// carried on with as a null, which is what the original does.
//
// The fourth argument picks one of two key pairs and one of two world fields;
// any other value skips that block entirely. The selected profile supplies the name.
//
// GarageCarPreviewSession owns the once initialization at 0x007BF028,
// including the failed-initialization guard and process-exit registration.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

constexpr auto kWorld = NFS_DATA_LOCATION(bss_0091CF90);
// The record table the car name is read out of, stride 0xD0.
constexpr auto kRows = NFS_DATA_LOCATION(bss_009B09D8);
// The pool the screen object comes out of.
constexpr auto kVtable = NFS_DATA_LOCATION(rdata_008B74E4, 0x10);

// 0x00586290: thiscall, one stack word, `ret 0x4`. Ours since
// 14 September -- frontend/screenbaseconstruct.cpp -- hence `CodeAt`.
using BaseFn = void NFS_THISCALL(void* self, void* first);

// 0x00648DB0: thiscall, four stack words, `ret 0x10`. Still the original's.
using ScreenInitFn = void NFS_THISCALL(void* screen, int first, unsigned key,
                                       const char* name, int last);

// 0x00644060: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::ApplyToggle_644060.
using ToggleFn = void NFS_THISCALL(void* screen, unsigned char wanted);

// 0x005251E0: cdecl, two stack words, bare `ret`. Ours:
// nfs::frontend::SelectNodeOfKind2_5251e0.
using SelectFn = void*(const char* screen, const void* key);

// 0x00515D70: cdecl, variadic. Ours: nfs::frontend::FEString::Format.
using StoreFn = int(void* record, const char* format, ...);

// 0x00652AD0: a cdecl jump into malloc, so CodeAt with the plain signature.

// 0x007A9090: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::str::GatherPassFlags_7a9090.
using PassFlagsFn = void NFS_THISCALL(void* self, const char* name);

// 0x00515E20: cdecl, variadic. Ours: nfs::str::FormatIgnoringSize.
using FormatFn = int(char* destination, int size, const char* format, ...);

// 0x005AF1C0: cdecl, one stack word. Ours: nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

// 0x00515C00: cdecl, two stack words. Ours:
// nfs::frontend::PublishField_515c00.
using PublishFn = void(void* field, unsigned value);



}  // namespace

void* NFS_THISCALL ConstructGarageMain_7beed0(void* self, void* first,
                                              void* host, int* index,
                                              int mode) {
    auto* const obj = static_cast<GarageMainScreen*>(self);
    ::nfs::CodeAt<BaseFn>(0x00586290u)(self, first);

    obj->vtable = NFS_LOCATION_ADDRESS(kVtable);
    ::nfs::StoreWord(self, 0x34, 0u);
    unsigned char* const flagSet = Bytes(self, 0x38);
    obj->unk_30 = 1u;
    At<unsigned>(flagSet, 0x0) = 0u;
    At<unsigned>(flagSet, 0x4) = 0u;
    At<unsigned>(flagSet, 0x8) = 0u;
    At<unsigned>(flagSet, 0xc) = 0u;
    At<unsigned>(flagSet, 0x10) = 0u;
    obj->host = host;
    obj->mode = mode;
    obj->posesPending = 0u;
    obj->unk_6c = 1u;
    obj->unk_74 = 0u;
    obj->inputAxesEnabled = 0u;
    obj->firstAxisBits = 0u;
    obj->secondAxisBits = 0u;
    obj->pairedAxisBits = 0u;
    obj->unk_88 = -1;

    // 0x007BEF62.
    void* screen = ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem, 0x28cu, nullptr);
    if (screen != nullptr) {
        ::nfs::message::ActionQueue::Construct(screen, static_cast<int>(0), 0x82d21520u, reinterpret_cast<const void*>(reinterpret_cast<const char*>(NFS_AT(rdata_008B7F8C))), // "GarageMainScreen"
            0);
    } else {
        screen = nullptr;
    }
    obj->inputQueue = static_cast<::nfs::message::ActionQueue*>(screen);
    reinterpret_cast<::nfs::message::ActionQueue*>(screen)->SetEnabled(1u);

    if (mode == 0) {
        // 0x007BEF9F.
        obj->unk_64 = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            obj->packageName,
            reinterpret_cast<const void*>(0xdb8ccef6u));
        obj->unk_68 = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            obj->packageName,
            reinterpret_cast<const void*>(0x83003e0du));
        const char* const named = attrib::UserProfile::Name(
            reinterpret_cast<const attrib::UserProfile*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x10)));
        ::nfs::frontend::FEString::Format(
            obj->unk_68,
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),  // "%s"
            named);
    } else if (mode == 1) {
        // 0x007BEFE3.
        obj->unk_64 = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            obj->packageName,
            reinterpret_cast<const void*>(0xdb8ccef7u));
        obj->unk_68 = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
            obj->packageName,
            reinterpret_cast<const void*>(0x83003e0eu));
        const char* const named = attrib::UserProfile::Name(
            reinterpret_cast<const attrib::UserProfile*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x14)));
        ::nfs::frontend::FEString::Format(
            obj->unk_68,
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),  // "%s"
            named);
    }

    At<void*>(self, 0x2c) = &GarageCarPreviewSession::Global();
    GarageMainScreen::SetRideInfo(obj, reinterpret_cast<unsigned*>(index),
        __builtin_bit_cast(int, obj->unk_30));

    obj->unk_54 = 0u;

    // 0x007BF0A8.
    void* chain = ::nfs::memory::runtime::Allocate(0x590u);
    if (chain != nullptr) {
        FrontEndRenderingCar::Construct(
            static_cast<FrontEndRenderingCar*>(chain), nullptr,
            __builtin_bit_cast(int, reinterpret_cast<unsigned>(obj->host)));
    } else {
        chain = nullptr;
    }
    obj->unk_34 = chain;

    // 0x007BF0D5.
    void* defaults = ::nfs::memory::runtime::Allocate(0x140u);
    if (defaults != nullptr) {
        ::nfs::camera::ConstructDampedPoseCameraMover(
            defaults, reinterpret_cast<unsigned>(obj->host));
    } else {
        defaults = nullptr;
    }
    obj->poseController = defaults;

    ::nfs::Named<PassFlagsFn>(&::nfs::str::GatherPassFlags_7a9090)(
        flagSet, reinterpret_cast<const char*>(NFS_AT(rdata_008B750C)));  // "BACKDROP"

    // 0x007BF118: the car's name field, under the hash of "CAR_NAME_<name>".
    void* const record = Bytes(Global<void*>(NFS_LOCATION_ADDRESS(kRows)),
                               static_cast<unsigned>(*index) * 0xd0u);
    char buffer[0x20];
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
        buffer, 0x20,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7500)),  // "CAR_NAME_%s"
        record);
    ::nfs::Named<PublishFn>(&::nfs::frontend::PublishField_515c00)(
        obj->unk_64, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(buffer));

    (void)static_cast<volatile GarageMainScreen*>(obj)->host;

    GarageMainScreen::Update(obj, 0);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007beed0, nfs::frontend::ConstructGarageMain_7beed0);
NFS_DIAGNOSTIC_CODE(0x007beed0, nfs::frontend::ConstructGarageMain_7beed0);
