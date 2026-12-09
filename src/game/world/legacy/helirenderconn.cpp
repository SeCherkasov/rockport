#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/render_frame_stamp.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/world/legacy/helirenderconn.h"
#include "game/car/render/heli_render_transform.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



// HeliRenderConn, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The service packet 0x007394E0 hands over: vtable 0x008B47C0, a flag
// byte, and a float.
struct HeliServicePacket {
    unsigned vtable;
    unsigned char visible;
    unsigned char pad[3];
    float amount;
    unsigned char unknown0c[8];
};
// 7394F5 allocates the full packet, leaving its tail untouched.
static_assert(offsetof(HeliServicePacket, amount) == 0x08);
static_assert(sizeof(HeliServicePacket) == 0x14);

using Service7394e0Fn = bool NFS_THISCALL(void* self, void* packet);

}  // namespace

// 0x007394E0, 154 bytes. HeliRenderConn::OnFetch. The packet is visible
// when +0x1B4 is not below +0x1B0 (unsigned) and +0x1B0 is not zero; its
// amount is +0x1B8. Serviced (0x006E9E40): the connection is updated
// (0x00739420) with the packet and the stack argument; refused: byte +0x60
// is set. The EH frame only unwinds. Thiscall, `ret 0x4`.
void NFS_THISCALL OnFetch_7394e0(void* self, void* extra) {
    auto* const heli = static_cast<::nfs::world::HeliRenderConn*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    const unsigned first = At<unsigned>(at, 0x1b0);
    bool visible = false;
    if (At<unsigned>(at, 0x1b4) >= first && first != 0) {
        visible = true;
    }
    HeliServicePacket packet;
    packet.amount = heli->field_1b8;
    packet.vtable = NFS_AT(rdata_008B47C0);
    packet.visible = visible;
    if (::nfs::CodeAt<Service7394e0Fn>(0x006e9e40u)(self, &packet)) {
        ::nfs::car::HeliRenderTransform::Update(self,
            reinterpret_cast<unsigned>(&packet), reinterpret_cast<unsigned>(extra));
        return;
    }
    heli->field_60 = 1;
}

}  // namespace nfs::world

// 0x007511E0, 437 bytes. thiscall, `ret 0x8` -- the object arrives in ecx and
// the callee drops two stack words itself. It is slot 22 of vtable 0x008B5228.
//
// The body prepares one submission for 0x0074E160 out of the object's own
// transform, the request handed to it, and a mirroring flag.
//
// The opening is a stamp: when `[self+0x1B0]` is not the tick at 0x00982B78,
// `[self+0x1B8]` is reset to the bit pattern 0x497423F0 -- a large float that
// the clamp below then only ever lowers -- and the tick is copied in either
// way. The global is read twice, at 0x007511F3 and again at 0x0075120B, and
// both reads are written out.
//
// Two guards follow and both simply leave: a non-zero byte at `[self+0x60]`,
// and `[self+0x28]` other than 3.
//
// The request carries an intrusive list at `[request+0x44]`; an empty one (the
// head word pointing at the head itself), a null, or an owner of zero skips the
// whole middle. Otherwise the owner -- the node less four -- is asked its
// vtable slot at +0x24, and when that says no, slot +0x10 is asked for an
// object whose `[object+0x94]` is compared with `[self+0x30]`; equal means the
// whole call is dropped.
//
// `[request+0x4]` of 1, 2 or 3 then runs the clamp: 0x004AAB60 is asked, with
// the owner in ecx and `self+0x1A0` on the stack, for a number, and
// `[self+0x1B8]` keeps whichever of the two is smaller. The predicate is
// `test ah,0x5` with `jp` at 0x00751297, which is `!(current < answer)`, so an
// incomparable pair keeps the answer.
//
// The submission itself needs `[self+0x44]` -- a null one leaves -- and a rank
// from 0x006BF530. With the mirroring flag set, `[request+0x4]` must be 4 and
// the rank below 3, or nothing is submitted.
//
// What goes out: a sixty-four byte copy of `self+0x170` made by 0x00444FE0,
// with its third row negated when mirroring is asked for; the three words of
// its fourth row lifted out into a vector of their own and then zeroed in the
// copy; and nine more words. 0x0074E160 ends `ret 0x30`, which is the twelve
// stack words counted here, and takes `[self+0x44]` in ecx.
//
// A success answer of that call, with `[request+0x4]` not above 3, stamps the
// tick into `[self+0x1B4]`.
//
// Every four-byte touch of the copy goes through `__builtin_memcpy`: the same
// words are negated as floats and lifted and cleared as bit patterns, and at
// -O3 strict aliasing would let one of the two disappear.

namespace nfs::world {
namespace {

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

float LoadFloat(const void* base, unsigned offset) {
    float value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
void StoreWord(void* base, unsigned offset, T value) {
    static_assert(sizeof(T) == 4, "these fields are a word wide");
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

// The owner's two vtable slots, thiscall with nothing on the stack.
using FlagFn = unsigned char NFS_THISCALL(void* self);
using SubjectFn = void* NFS_THISCALL(void* self);

// 0x004AAB60 -- `ret 0x4`, owner in ecx, one stack word; the answer stays on
// the register stack, where `fcomp` picks it up, so it is eighty bits wide.
using ClipFn = long double NFS_THISCALL(void* self, void* place);

// 0x00444FE0 -- cdecl, bare `ret`, (destination, source); a sixty-four byte
// copy, and the destination is the first word.
using CopyFn = void(void* destination, const void* source);

// 0x0074E160 -- `ret 0x30`, the device in ecx, twelve stack words.
using SubmitFn = unsigned char NFS_THISCALL(void* self, void* request,
                                            const void* offsetVector,
                                            const void* transform, void* first,
                                            void* second, void* third,
                                            int style, int zero, int mirrored,
                                            int tag, int slotA, int slotB);

constexpr unsigned kStampAt = 0x1b0u;
constexpr unsigned kDoneStampAt = 0x1b4u;
constexpr unsigned kClampAt = 0x1b8u;
constexpr unsigned kTagAt = 0x1bcu;
constexpr unsigned kPlaceAt = 0x1a0u;
constexpr unsigned kTransformAt = 0x170u;
constexpr unsigned kCornerAt = 0x70u;
constexpr unsigned kDeviceSlotAt = 0x1628u;

constexpr unsigned kListAt = offsetof(::nfs::render::SceneView, firstCameraMover);
constexpr unsigned kModeAt = offsetof(::nfs::render::SceneView, index);

// The head word of the list embedded at `request+0x44` points at its own head
// when the list is empty; the node sits four bytes into its owner.
unsigned char* ListOwner(void* request) {
    unsigned char* const node = At<unsigned char*>(request, kListAt);
    if (node == static_cast<unsigned char*>(Member(request, kListAt))) {
        return nullptr;
    }
    if (node == nullptr) {
        return nullptr;
    }
    unsigned char* const owner = node - 4;
    if (owner == nullptr) {
        return nullptr;
    }
    return owner;
}

}  // namespace

// 0x007511E0. thiscall, `ret 0x8`.
void NFS_THISCALL HeliRenderConn_OnRender(void* self, void* request, int mirrored) {
    auto* const heli = static_cast<::nfs::world::HeliRenderConn*>(self);
    if (At<void*>(self, kStampAt) != reinterpret_cast<void*>(::nfs::render::RenderFrameStamp())) {
        StoreWord(self, kClampAt, 0x497423f0u);
    }

    const unsigned char busy = heli->field_60;
    StoreWord(self, kStampAt, ::nfs::render::RenderFrameStamp());
    if (busy != 0) {
        return;
    }
    if (heli->field_28 != 3) {
        return;
    }

    unsigned char* const owner = ListOwner(request);
    if (owner != nullptr) {
        if (Slot<FlagFn>(owner, 0x24u)(owner) == 0) {
            void* const subject = Slot<SubjectFn>(owner, 0x10u)(owner);
            if (subject != nullptr &&
                At<unsigned>(subject, 0x94u) == heli->field_30) {
                return;
            }
        }

        const int mode = At<int>(request, kModeAt);
        if (mode == 1 || mode == 2 || mode == 3) {
            const long double answer = ::nfs::CodeAt<ClipFn>(0x004aab60u)(
                owner, Member(self, kPlaceAt));
            const float current = LoadFloat(self, kClampAt);
            if (current < answer) {
                StoreWord(self, kClampAt, current);
            } else {
                StoreWord(self, kClampAt, static_cast<float>(answer));
            }
        }
    }

    void* const device = heli->field_44;
    if (device == nullptr) {
        return;
    }

    const int rank = ::nfs::render::SceneViewLayout::RequestedCameraMode();
    if (mirrored != 0) {
        if (At<int>(request, kModeAt) != 4) {
            return;
        }
        if (rank >= 3) {
            return;
        }
    }

    alignas(16) unsigned char transform[64];
    ::nfs::Named<CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(transform, Member(self, kTransformAt));

    int style = 0;
    if (mirrored != 0) {
        style = 0x401;
        StoreWord(transform, 0x20u, -LoadFloat(transform, 0x20u));
        StoreWord(transform, 0x24u, -LoadFloat(transform, 0x24u));
        StoreWord(transform, 0x28u, -LoadFloat(transform, 0x28u));
    }

    unsigned offsetVector[3];
    offsetVector[0] = LoadWord(transform, 0x30u);
    offsetVector[1] = LoadWord(transform, 0x34u);
    offsetVector[2] = LoadWord(transform, 0x38u);

    const int slot = At<int>(device, kDeviceSlotAt);
    void* const corner = Member(self, kCornerAt);

    StoreWord(transform, 0x30u, 0u);
    StoreWord(transform, 0x34u, 0u);
    StoreWord(transform, 0x38u, 0u);

    const unsigned char accepted = ::nfs::CodeAt<SubmitFn>(0x0074e160u)(
        device, request, offsetVector, transform, corner, corner, corner, style,
        0, mirrored, At<int>(self, kTagAt), slot, slot);
    if (accepted == 0) {
        return;
    }
    if (At<int>(request, kModeAt) > 3) {
        return;
    }
    StoreWord(self, kDoneStampAt, ::nfs::render::RenderFrameStamp());
}


unsigned HeliRenderConn::ServicePacketSize() { return sizeof(HeliServicePacket); }
}  // namespace nfs::world

NFS_BIND_CODE(0x007394e0, nfs::world::OnFetch_7394e0);
NFS_DIAGNOSTIC_CODE(0x007394e0, nfs::world::OnFetch_7394e0);
NFS_BIND_CODE(0x007511e0, nfs::world::HeliRenderConn_OnRender);
NFS_DIAGNOSTIC_CODE(0x007511e0, nfs::world::HeliRenderConn_OnRender);

NFS_BIND_CODE(0x00736670, nfs::world::HeliRenderConn::ServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x00736670, nfs::world::HeliRenderConn::ServicePacketSize);
