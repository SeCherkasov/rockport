#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/legacy/blankrecord.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/file/archives/block_decompression.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/loading/events.h"
#include "game/memory/pools/slotpool.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a17b0.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::message {
unsigned* MNotifyMovieFinished__GetKind(unsigned* out);
void* NFS_THISCALL InitId_56aa30(void* self);
}  // namespace nfs::message



// Bodies of zFe2.obj that have no file of their own yet.

namespace nfs::frontend {
// 0x00564D60, 22 bytes. Slot number of the item in this pool (0x0045F1C0,
// thiscall `ret 0x4`, same ecx); al is one when it is not negative, the
// upper bytes of eax stay the callee's (`mov al,cl` at 0x00564D71).
// Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL Contains_564d60(void* self, void* item) {
    const int index =
        memory::SlotPool::FindIndex(static_cast<const memory::SlotPool*>(self), item);
    return (static_cast<unsigned>(index) & 0xffffff00u) |
           (index >= 0 ? 1u : 0u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using LoadFn_5504d0 = int(const void* name, unsigned first, unsigned second,
                          unsigned third);

}  // namespace

// 0x00564F90, 20 bytes. Loads the named package with no callback
// (0x00507DC0 with three zero words). Cdecl, `ret`.
int Load_564f90(const void* name) {
    return ::nfs::CodeAt<LoadFn_5504d0>(0x00507dc0u)(name, 0u, 0u, 0u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0056FD30, 37 bytes. Both slot pools held at 0x91CF9C and 0x91CFA0 are
// deleted (0x466330, cdecl, one word each; one `add esp,0x8`); only the

// 0x00565FE0, 33 bytes. Constructor of a 0x96-element array of four-byte
// items at +0x12: the `eh vector constructor iterator` (0x7C90A0,
// stdcall, five words) with the element constructor 0x565FB0 and
// destructor 0x565FC0. Answers the object. Thiscall, no stack words, `ret`.
void* NFS_THISCALL Construct_565fe0(void* self) {
    using ElementFn = void NFS_THISCALL(void* element);
    ::nfs::array::ConstructElements(
        static_cast<unsigned char*>(self) + 0x12, 4, 0x96,
        ::nfs::CodeAt<ElementFn>(0x00565fb0u),
        &DestroyBlankRecord);
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using NotifyFn_567170 = unsigned NFS_THISCALL(void* self, unsigned target,
                                              unsigned first, unsigned hash,
                                              unsigned second, unsigned third,
                                              unsigned kind);

}  // namespace

// 0x00567170, 29 bytes. Sends message 0x9D73BC16 to the argument through
// slot +0x04 of the object at +0x34 (thiscall, six words, pushed at
// 0x00567179..0x00567186: target, 0, hash, 0, 0, 5). Thiscall, one stack
// word, `ret 0x4`.
unsigned NFS_THISCALL Send_567170(void* self, unsigned target) {
    void* const sink = At<void*>(self, 0x34u);
    return Slot<NotifyFn_567170>(sink, 0x4u)(sink, target, 0u, 0x9d73bc16u,
                                             0u, 0u, 5u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0056aa70, 183 bytes. Message handler: on id 0xc98356ba, when script
// 0x5079c8f8 is set on +0x2c and child 0x53d9eb7e of +0x10 does not yet
// hold it, selects it; when script 0x5a8e4ebe is set on +0x2c and no
// longer running, pops the screen stack (0x91cadc) and dispatches a
// message of kind 0x20d60dbf (0x0056ab0e, 0x0056ab1b). Thiscall, ret 0x10.
void NFS_THISCALL Handle_56aa70(void* self, unsigned id, unsigned, unsigned,
                                unsigned) {
    auto* const object = static_cast<::nfs::frontend::Class_008A17B0*>(self);
    using IsScriptSetFn = unsigned char(void*, unsigned);
    using ChildHoldsFn = unsigned char(void*, unsigned, unsigned);
    using PopScreensFn = void NFS_THISCALL(void*, int);
    using InitMessageFn = void* NFS_THISCALL(void*);
    using DispatchFn = void NFS_THISCALL(void*, unsigned);
    if (id != 0xc98356bau) {
        return;
    }
    if (::nfs::CodeAt<IsScriptSetFn>(0x00514da0u)(object->field_2c,
                                           0x5079c8f8u) != 0 &&
        ::nfs::CodeAt<ChildHoldsFn>(0x00524a10u)(object->field_10, 0x53d9eb7eu,
                                          0x5079c8f8u) == 0) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(object->field_10), 0x53d9eb7eu, 0x5079c8f8u, 1);
    }
    if (::nfs::CodeAt<IsScriptSetFn>(0x00514da0u)(object->field_2c,
                                           0x5a8e4ebeu) == 0) {
        return;
    }
    if (::nfs::CodeAt<IsScriptSetFn>(0x00514df0u)(object->field_2c,
                                           0x5a8e4ebeu) != 0) {
        return;
    }
    ::nfs::frontend::ScreenPackageStack::PopAs<PopScreensFn>(NFS_OBJ(publishedFrontendController), 0);
    unsigned char message[0x10];
    void* const built = ::nfs::Named<InitMessageFn>(&::nfs::message::InitId_56aa30)(message);
    ::nfs::CodeAt<DispatchFn>(0x00654af0u)(built, 0x20d60dbfu);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// Shared head of 0x0056b5c0 and 0x0056b6a0, written inline in both by
// the original: clears byte 0x91cf68, dispatches a movie-finished message
// {kind from 0x56b4f0, 0, 0x10, 0} with word 0x20d60dbf, then pops the
// screen stack held at 0x91cadc.
[[gnu::always_inline]] inline void PostMovieFinished_56b5c0() {
    using KindFn = unsigned*(unsigned*);
    using DispatchFn = void NFS_THISCALL(void*, unsigned);
    using PopScreensFn = void NFS_THISCALL(void*, int);
    MovieRequestState::SetActive(false);
    unsigned kind;
    ::nfs::Named<KindFn>(&::nfs::message::MNotifyMovieFinished__GetKind)(&kind);
    unsigned message[4];
    message[0] = kind;
    message[1] = 0;
    message[2] = 0x10;
    message[3] = 0;
    ::nfs::CodeAt<DispatchFn>(0x00654af0u)(message, 0x20d60dbfu);
    ::nfs::frontend::ScreenPackageStack::PopAs<PopScreensFn>(NFS_OBJ(publishedFrontendController), 0);
}

// Tail of both: new EFadeScreenOn(0) from the event pool (0x627400, 0xc
// bytes, constructor 0x62c9a0 run only on a non-null block).
[[gnu::always_inline]] inline void StartFadeIn_56b5c0() {
    using AllocateFn = void*(unsigned);
    using FadeCtorFn = void NFS_THISCALL(void*, int);
    void* const block = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0xc);
    if (block != nullptr) {
        ::nfs::frontend::FadeScreenEvent::Construct(block, 0);
    }
}
}  // namespace

// 0x0056b5c0, 150 bytes. Movie finished: posts the notice, pops the
// screen and starts a fade-in. Cdecl, bare ret; the EH frame only guards
// the event allocation.
void Finish_56b5c0() {
    PostMovieFinished_56b5c0();
    StartFadeIn_56b5c0();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00571FB0, 67 bytes. The data of a resource: a 0x00030203 record
// (+0x18) answers the pointer at +0x14 as it is; a 0x00030210 record has
// its packed block (at +0xC of the record, unpacked size at +0x8 of it)
// unpacked into a new heap block (Heap_Alloc, 0x00465A70, cdecl, flags
// 0; BlockDecompressor::Decode, 0x00650350, cdecl) stored at +0x14 and answered;
// anything else answers null. Thiscall, bare `ret`.
using HeapAlloc571fb0Fn = void*(unsigned bytes, unsigned flags);

void* NFS_THISCALL GetData_571fb0(void* self) {
    void* const record = At<void*>(self, 0x18);
    const unsigned kind = At<unsigned>(record, 0x0);
    if (kind == 0x00030203u) {
        return At<void*>(self, 0x14);
    }
    if (kind != 0x00030210u) {
        return nullptr;
    }
    void* const packed = static_cast<unsigned char*>(record) + 0xc;
    void* const block = ::nfs::Named<HeapAlloc571fb0Fn>(&::nfs::memory::HeapAlloc)(
        At<unsigned>(packed, 0x8), 0u);
    auto& image = At<void* volatile>(self, 0x14);
    image = block;
    file::BlockDecompressor::Decode(packed, block);
    return image;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00574BF0, 39 bytes. On message 0x0C407210 the registry at 0x91CADC is
// sent 0x81017864 with the first argument and 0xFF (0x516C50, thiscall,
// three words). `this` is never read, but it is a table slot and the
// direct callers (0x00520A1C) load ecx. Thiscall, two words, `ret 0x8`.
void NFS_THISCALL Notify_574bf0(void* /*self*/, void* data,
                                unsigned message) {
    if (message != 0x0c407210u) {
        return;
    }
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x81017864u),
        static_cast<const char*>(data), 0xff);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005782D0, 29 bytes. Allocates 20 bytes per element from gFastMem
// (0x005D29D0 on 0x00925B30, tag 0x00890F10); ecx on entry is never read.
// Stdcall, one stack word, `ret 0x4`.
void* NFS_STDCALL Allocate_5782d0(unsigned count) {
    return ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, count * 20u,
        reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x00652B10: a five-byte `jmp 0x7C7250` onto the CRT free; the original
// calls it cdecl with one word and clears it itself.
using FreeFn = void* (void* block);

}  // namespace

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00564d60, nfs::frontend::Contains_564d60);
NFS_DIAGNOSTIC_CODE(0x00564d60, nfs::frontend::Contains_564d60);
NFS_BIND_CODE(0x00564f90, nfs::frontend::Load_564f90);
NFS_DIAGNOSTIC_CODE(0x00564f90, nfs::frontend::Load_564f90);
NFS_BIND_CODE(0x00565fe0, nfs::frontend::Construct_565fe0);
NFS_DIAGNOSTIC_CODE(0x00565fe0, nfs::frontend::Construct_565fe0);
NFS_BIND_CODE(0x00567170, nfs::frontend::Send_567170);
NFS_DIAGNOSTIC_CODE(0x00567170, nfs::frontend::Send_567170);
NFS_BIND_CODE(0x0056aa70, nfs::frontend::Handle_56aa70);
NFS_DIAGNOSTIC_CODE(0x0056aa70, nfs::frontend::Handle_56aa70);
NFS_BIND_CODE(0x0056b5c0, nfs::frontend::Finish_56b5c0);
NFS_DIAGNOSTIC_CODE(0x0056b5c0, nfs::frontend::Finish_56b5c0);
NFS_BIND_CODE(0x00571fb0, nfs::frontend::GetData_571fb0);
NFS_DIAGNOSTIC_CODE(0x00571fb0, nfs::frontend::GetData_571fb0);
NFS_BIND_CODE(0x00574bf0, nfs::frontend::Notify_574bf0);
NFS_DIAGNOSTIC_CODE(0x00574bf0, nfs::frontend::Notify_574bf0);
NFS_BIND_CODE(0x005782d0, nfs::frontend::Allocate_5782d0);
NFS_DIAGNOSTIC_CODE(0x005782d0, nfs::frontend::Allocate_5782d0);
