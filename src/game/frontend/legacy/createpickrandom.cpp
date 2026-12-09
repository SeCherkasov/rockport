#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/thread_launcher.h"
#include "game/thread/thread_handle.h"
#include "core/hook.h"
#include "game/frontend/screens/web_offer_screen.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/frontend_thread_worker.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

unsigned NFS_THISCALL nfs::frontend::FrontendThreadWorker::StoreBufferSize(
    FrontendThreadWorker* self, unsigned bytes) {
    self->bufferBytes = bytes;
    return bytes;
}
NFS_BIND_CODE(0x005264d0, nfs::frontend::FrontendThreadWorker::StoreBufferSize);
NFS_DIAGNOSTIC_CODE(0x005264d0, nfs::frontend::FrontendThreadWorker::StoreBufferSize);

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
}  // namespace nfs::frontend




namespace nfs::frontend {

                                             // 0x00514c70
void ClearSubtree(void* node);
                                            // 0x00514cc0
void* NFS_THISCALL LookupName(void* self, const char* name);
              // 0x00516af0
                                    // 0x0056bc10, 0x0056bc60
                       // 0x00586d90
       // 0x00592410
           // 0x005b1360
  // 0x005b8400
void* NFS_THISCALL FindByMatcher(void* self, const void* key);

}  // namespace nfs::frontend

namespace nfs::frontend {

      // 0x00513140
void NFS_THISCALL StoreQuad_513470(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth);
            // 0x0051ddf0
void NFS_THISCALL Start_521be0(void* self, void* context);

}  // namespace nfs::frontend

namespace nfs::math {

// vecmid.cpp -- 0x005B3630. Declared with the float signature of the
// definition so that `make decls` compares like with like; the two call sites
// in this file take its address and call it through an all-unsigned signature
// instead, because MSVC moved those four words as integers and an x87 round
// trip is not the same store.
unsigned RandomBelow(unsigned bound);

}  // namespace nfs::math

namespace nfs::sweep13 {

                                              // 0x00796d30
void* GetSingleton_79bac0();
                                              // 0x0079bac0

}  // namespace nfs::sweep13

namespace nfs::net {

void* NFS_THISCALL Field_78be30(void* self);
                              // 0x0078be30
void* NFS_THISCALL LockedElementAt_7908d0(void* self, int index);
         // 0x007908d0
                         // 0x00790a60

}  // namespace nfs::net

namespace nfs::thread {

                                      // 0x007ec268


}  // namespace nfs::thread

namespace nfs::sweep52 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// A string of the game named by its address. The original pushes the same
// imm32; nothing is folded, so this needs no barrier.
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// ---------------------------------------------------------------- the game

// The two objects every screen body in this band speaks to. 0x0091CADC is the
// message hub; 0x0091CF90 is the settings block whose flag word at +0x12C the
// handlers raise and clear.
inline void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

// 0x00652AD0 and 0x00652B00 are five-byte relays we have replaced. `CodeAt`
// says "the code that lives here"; `OriginalAt` on them would come back to us.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}
inline void Release(void* block) {
    ::nfs::memory::runtime::Release(block);
}

// The four posters. Their operands were read off the bytes: ret 0x10 over four
// stack arguments for three of them, a bare ret for the pair that takes its
// arguments cdecl.
inline void Post(unsigned key, void* target, int third, int fourth) {
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(Hub()), key,
        static_cast<const char*>(static_cast<const void*>(target)), third, fourth);
}

// "Detach entry": the tail six bodies of the band share. The selection is
// looked up, the tagged node inside it is made current and its +0x10 cleared.
inline void DetachEntry(void* selection, unsigned tag) {
    if (selection == nullptr) {
        return;
    }
    void* const node = static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(reinterpret_cast<const void*>(tag));
    if (node == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(selection)->MakeScriptCurrent(node, 0);
    At<unsigned>(node, 0x10) = 0;
}

}  // namespace

// --------------------------------------------------------------------------
// Constructors, and the two get-or-create singletons.
//
// Every one of them allocates through the relay at 0x00652AD0, writes its
// vtable word, and gives the object back in eax. The `mov eax,0x1c` in
// 0x00526320 and the `xor ecx,ecx` before it are dead: nothing reads either
// before the call that follows overwrites them.

// 0x005201E0. cdecl over one argument: a bare `ret`.
void* Create_5201e0(void* argument) {
    void* const object = Allocate(0x2cu);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::Named<void* NFS_THISCALL(void*, void*)>(&::nfs::frontend::ConstructBaseScreen_586290)(object,
                                                                    argument);
    At<unsigned>(object, 0x0) = NFS_AT(rdata_0089B230, 0x58);
    return object;
}

// 0x005203D0.
void* Create_5203d0(void* argument) {
    void* const object = Allocate(0x774u);
    if (object == nullptr) {
        return nullptr;
    }
    ::nfs::frontend::WebOfferScreen::Initialize(object, argument);
    At<unsigned>(object, 0x0) = NFS_AT(rdata_0089B230, 0x70);
    return object;
}

// 0x00526540. Note the gap: +0x08 is never written, and the byte at +0x24 is
// cleared with `cl`, not a word.
void* Create_526540() {
    void* const object = Allocate(0x28u);
    if (object == nullptr) {
        return nullptr;
    }
    At<unsigned>(object, 0x0) = NFS_AT(rdata_0089CCE0);
    At<unsigned>(object, 0x4) = 1;
    At<unsigned>(object, 0xc) = 0x1000u;
    At<unsigned>(object, 0x10) = 0;
    At<unsigned>(object, 0x14) = 0;
    At<unsigned>(object, 0x18) = 0;
    At<unsigned>(object, 0x1c) = 0;
    At<unsigned>(object, 0x20) = 0;
    At<unsigned char>(object, 0x24) = 0;
    return object;
}

// 0x005241A0. `ret 8` and an answer in eax on every path. The three copies of
// the lookup are the original's: MSVC inlined the same two lines three times
// rather than keeping the value across the compare.
int NFS_THISCALL Confirm_5241a0(void* self, void*, int second) {
    if (second != 2) {
        return second;
    }
    const auto findPackage = [self] {
        const auto* const name = static_cast<const char*>(At<void*>(self, 0x10));
        return ::nfs::frontend::FEPackageManager::Current()->FindPackage(name);
    };
    void* const first = findPackage();
    void* const firstHolder = first != nullptr ? At<void*>(first, 0x8c) : nullptr;
    const unsigned current = At<unsigned>(firstHolder, 0x10);
    if (current != At<unsigned>(self, 0x40)) {
        void* const again = findPackage();
        void* const holder = again != nullptr ? At<void*>(again, 0x8c) : nullptr;
        At<unsigned>(self, 0x40) = At<unsigned>(holder, 0x10);
        return 2;
    }
    void* const again = findPackage();
    void* const holder = again != nullptr ? At<void*>(again, 0x8c) : nullptr;
    At<unsigned>(self, 0x40) = At<unsigned>(holder, 0x10);
    return -1;
}

// 0x00526580. The block is handed to the thread as its fourth argument, the
// one 0x007EC44F does not pass on; the thread's own argument is the object.
void NFS_THISCALL Start_526580(void* self, void* argument) {
    auto* const worker = static_cast<::nfs::frontend::FrontendThreadWorker*>(self);
    worker->field_8 = argument;
    void* const block = Allocate(worker->bufferBytes);
    At<void*>(self, 0x10) = block;
    ::nfs::thread::ThreadLauncher::Start(static_cast<unsigned char*>(self) + 0x14,
        CodeAddress<void*>(0x005265c0u), self,
                               reinterpret_cast<unsigned>(block),
                               worker->bufferBytes, At<int>(self, 0x20));
    worker->field_24 = 1;
}

// 0x005265F0. `ret 4` and the object back in eax: a destructor. Bit 0 of the
// argument is the "and free me" flag.
void* NFS_THISCALL Destroy_5265f0(void* self, int flags) {
    auto* const worker = static_cast<::nfs::frontend::FrontendThreadWorker*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089CCE0);
    if (worker->field_24 != 0) {
        ::nfs::CodeAt<void NFS_THISCALL(void*, int)>(0x005264e0u)(self, 0);
        ::nfs::thread::ThreadHandle::TerminateAndClose(static_cast<unsigned char*>(self) +
                                         0x14);
    }
    if ((flags & 1) != 0) {
        Release(self);
    }
    return self;
}

// 0x00521C40. Bare `ret` and nothing on the stack. Four byte guards decide
// whether anything happens at all: +0x2D and +0x2C must be clear, +0x2E set,
// +0x2F clear. The count comes from the network list and is kept at +0x38;
// the pick is reservoir sampling over the entries whose +0x24 is short of
// their +0x20 -- the first hit is taken outright, and each later one wins when
// RandomBelow of the running count answers zero. The bound is re-read from
// +0x38 every turn, as the original does, so a call inside the loop that
// changes it is seen.
void NFS_THISCALL PickRandom_521c40(void* self) {
    if (At<char>(self, 0x2d) != 0 || At<char>(self, 0x2c) != 0 ||
        At<char>(self, 0x2e) == 0 || At<char>(self, 0x2f) != 0) {
        return;
    }
    const int count = static_cast<int>(reinterpret_cast<unsigned>(
        ::nfs::net::Field_78be30(::nfs::sweep13::GetSingleton_79bac0())));
    At<int>(self, 0x38) = count;
    if (At<unsigned>(self, 0x40) != 2u) {
        return;
    }
    int chosen = -1;
    unsigned seen = 0u;
    int index = 0;
    while (index < At<int>(self, 0x38)) {
        void* const entry = ::nfs::net::LockedElementAt_7908d0(
            ::nfs::sweep13::GetSingleton_79bac0(), index);
        if (At<int>(entry, 0x24) < At<int>(entry, 0x20)) {
            ++seen;
            if (chosen < 0 || ::nfs::math::RandomBelow(seen) == 0u) {
                chosen = index;
            }
        }
        ++index;
    }
    if (chosen < 0) {
        return;
    }
    ::nfs::frontend::Start_521be0(
        self, ::nfs::net::LockedElementAt_7908d0(
                  ::nfs::sweep13::GetSingleton_79bac0(), chosen));
}

}  // namespace nfs::sweep52

NFS_BIND_CODE(0x005201e0, nfs::sweep52::Create_5201e0);
NFS_DIAGNOSTIC_CODE(0x005201e0, nfs::sweep52::Create_5201e0);
NFS_BIND_CODE(0x005203d0, nfs::sweep52::Create_5203d0);
NFS_DIAGNOSTIC_CODE(0x005203d0, nfs::sweep52::Create_5203d0);
NFS_BIND_CODE(0x00521c40, nfs::sweep52::PickRandom_521c40);
NFS_DIAGNOSTIC_CODE(0x00521c40, nfs::sweep52::PickRandom_521c40);
NFS_BIND_CODE(0x005241a0, nfs::sweep52::Confirm_5241a0);
NFS_DIAGNOSTIC_CODE(0x005241a0, nfs::sweep52::Confirm_5241a0);
NFS_BIND_CODE(0x00526540, nfs::sweep52::Create_526540);
NFS_DIAGNOSTIC_CODE(0x00526540, nfs::sweep52::Create_526540);
NFS_BIND_CODE(0x00526580, nfs::sweep52::Start_526580);
NFS_DIAGNOSTIC_CODE(0x00526580, nfs::sweep52::Start_526580);
NFS_BIND_CODE(0x005265f0, nfs::sweep52::Destroy_5265f0);
NFS_DIAGNOSTIC_CODE(0x005265f0, nfs::sweep52::Destroy_5265f0);
