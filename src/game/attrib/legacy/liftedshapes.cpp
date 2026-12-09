#include "game/attrib/collections/shared_surface_storage.h"
#include "game/car/physics/object_collision.h"
#include "game/car/physics/collision_geometry.h"
#include "game/attrib/instances/attrib.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"
#include "game/car/physics/rigidbody.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::world {
}  // namespace nfs::world



// 0x006A7290, 673 bytes, 172 instructions, thiscall, `ret 0x4` -- `this` in
// ecx (`mov esi,ecx` at 0x006A72AE) and one stack word. One caller:
// 0x006BB4D0.
//
// The one stack word is read exactly once, at 0x006A7346
// (`mov ecx,[esp+0x2a0]` with esp = S-8, that is [esp_entry+4]), and goes
// nowhere except into the second argument of 0x007640A0, which
// `world/drawliftedshape.cpp` declares as `float scale`. The original moves it
// with `mov`/`push` and never lets the coprocessor near it, so it is a word
// here and 0x007640A0 is reached through a signature whose second parameter
// is a word too: declared `float` on both sides, GCC emits `flds`/`fstps`
// for the hand-over, and a signalling NaN would come out quiet.
//
// The frame. Entry esp is E; after `push -1`, `push 0x87CD30`, `push fs:0`,
// `sub esp,0x278` and the four register pushes esp is S = E-0x294, and the
// epilogue confirms it: `mov ecx,[esp+0x288]` at 0x006A7516 reads S+0x288 =
// E-0xC, the saved fs:0 slot. Everything below is measured from S, and every
// object size is settled twice -- once by the spacing of the frame, once by
// how far the callee that builds it writes:
//
//   S+0x13   the byte the accept answer is parked in (0x006A7480)
//   S+0x14   a float scratch (0x006A73D8), reused at 0x006A74AD to hold the
//            allocation pointer -- two different lives, two variables here
//   S+0x18   the outer cursor
//   S+0x1C   the two-byte block 0x007640A0 packs (0x006A735B/0x006A7360
//            clear it, the callee overwrites both bytes)
//   S+0x20   `this`, saved at 0x006A72BF and restored at 0x006A74DD
//   S+0x24   the vector object, `this->[0xEC] + 0x70`
//   S+0x28   a 0x14-byte request: owner at +0x00, the constant 3 at +0x04
//            (0x006A7365) and a vec3 tail at +0x08. The tail is what both
//            0x007640A0 and 0x00698EA0 are handed; owner and the 3 are
//            written and never read again -- an inlined constructor whose
//            `this` (`lea ecx,[esp+0x3c]` at 0x006A7357, esp = S-0x14, so
//            S+0x28) is dead because 0x007640A0 is stdcall and ignores ecx.
//   S+0x3C   a CollectionHandle, 0x14 bytes; bound at 0x006A7436, released
//            at 0x006A748F
//   S+0x50   object A, 0xB0 bytes -- built by DynamicsCollisionGeometry::ResetEntry (+0x9C),
//            filled by DynamicsCollisionGeometry::FindIntersection, which writes as far as
//            +0xAC, and this body reads +0xAC, +0x70, +0x80, +0x84, +0x88
//   S+0x100  object B, 0x80 bytes -- ResetSlots_68a2d0 writes eight 0x10-byte
//            slots, and the 0x20 dwords copied out at 0x006A74D4 are the same
//            0x80 bytes
//   S+0x180  object C, 0xB0 bytes -- DynamicsCollisionGeometry::ResetEntry again
//   S+0x230  object D, 0x58 bytes -- Construct_4048c0, whose own body writes
//            up to 0x58; S+0x230+0x58 = S+0x288 = E-0xC, the fs:0 slot
//
// The guard is part of the body: `test ecx,ecx; je 0x6a7516` at 0x006A72BC
// refuses when the holder's vector has no first element, and the second
// refusal at 0x006A72D3 refuses when `(end - begin) >> 2` is nought. Object D
// is built after both, and the third refusal at 0x006A7318 -- begin == end on
// the re-read -- comes after it. Object D is never touched again: it is built
// and left standing, which is what the original does.
//
// What the body does. For every entry of the vector [holder+0x74, holder+0x78)
// -- the end re-read out of the vector object at the bottom of every turn
// (0x006A7504) -- it turns that entry into a drawn shape in object C
// (0x007640A0, stdcall, five stack words, `ret 0x14`), then walks the circular
// list whose head is `*(this+0x110)` and whose sentinel is `this+0x110`. A
// node is skipped unless bit 0 of its +0x44 is set and bit 3 is not; skipped
// unless 0x0068B8B0 accepts it against the target and object A; and skipped
// unless DynamicsCollisionGeometry::FindIntersection accepts A against C. What survives all
// three moves the target: the negated float at A+0xAC scales A's +0x80, +0x84
// and +0x88 into the target's +0x10, +0x14 and +0x18, and the target's flag
// byte at +0x1C takes bit 3.
//
// Then 0x00698EA0 (thiscall, seven stack words, `ret 0x1C`) is asked, with the
// handle bound off the node's +0x48 by 0x006E9660, and the handle is released
// whatever it answers. On yes the target's +0x1C takes bit 2 as well and a
// 0x88-byte message is taken from the bump arena and built by
// message::Construct_6211d0, whose 0x80-byte payload is object B copied by
// value (`sub esp,0x80` + `rep movs` of 0x20 dwords at 0x006A74C0..0x006A74D4,
// and the callee's `ret 0x80` takes it off again).
//
// Two dead things in the original are left out rather than transcribed: the
// `add eax,0x8` at 0x006A73FC (eax is overwritten at 0x006A7432 before any
// read) and the dead constructor `this` at 0x006A7357 described above. The
// MSVC exception frame and the state word it keeps at S+0x290 are not
// reproduced -- the module is built -fno-exceptions.
//
// Rounding: the original's only mid-expression narrowing is the `fstp
// DWORD PTR [esp+0x14]` at 0x006A73D8, so the negated A+0xAC goes through a
// volatile float slot. The three axis stores at 0x006A740D, 0x006A741E and
// 0x006A742F are stores to memory floats and narrow by themselves.

namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world

namespace nfs::car {
}  // namespace nfs::car


namespace nfs::sweep21 {
}  // namespace nfs::sweep21

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The 0x14-byte block at S+0x28. Its first two fields are written by the
// inlined constructor and read by nobody; the tail is the vec3 0x007640A0
// clears and 0x00698EA0 is handed.
struct Request {
    void*    owner;    // +0x00, 0x006A7338
    unsigned kind;     // +0x04, 0x006A7365
    float    cleared[3];  // +0x08
};
static_assert(sizeof(Request) == 0x14, "the request block is 0x14 bytes");

// The 0x80 bytes 0x006211D0 takes by value. The payload type in
// `message/messageconstruct.cpp` is file-local, so the address is reached with
// a local type of the same width; the operand of our `ret` has to come out 0x80
// either way.
struct Payload {
    unsigned word[32];
};
static_assert(sizeof(Payload) == 0x80, "the payload is 0x80 bytes");

// 0x007640A0 -- stdcall, five stack words, `ret 0x14`; ours
// (nfs::world::DrawLiftedShape_7640a0). Its second parameter is a float
// there and a word here for the reason given at the head of the file; both
// occupy the same single stack slot.
using DrawShapeFn = void NFS_STDCALL(const void* source, unsigned scale,
                                     void* target, void* cleared,
                                     void* packed);

// 0x0068B8B0 -- thiscall, two stack words, `ret 0x8`; not ours.
using TestNodeFn = unsigned char NFS_THISCALL(void* self, void* target,
                                              void* record);

// 0x00698EA0 -- thiscall, seven stack words, `ret 0x1C`; not ours.
using AskFn = unsigned char NFS_THISCALL(void* self, const float* axes,
                                         void* span, void* slots,
                                         void* shape, float* cleared,
                                         CollectionHandle* handle,
                                         void* table);

// The real vtable of the sub-object at `this+0x48`: `mov eax,[esi+0x48]`
// reads the table, `lea ecx,[esi+0x48]` the object, `call [eax+0x4]` the
// second slot.
using AskSlotFn = void* NFS_THISCALL(void* self);

// 0x00627400 -- cdecl, one word, bare `ret`; ours (nfs::memory::BumpAllocate).
using AllocateFn = void*(unsigned bytes);

// 0x006211D0 -- thiscall, `ret 0x80`; ours (nfs::message::Construct_6211d0).
using BuildMessageFn = void* NFS_THISCALL(void* self, Payload payload);

}  // namespace

void NFS_THISCALL RigidBody_DoObbCollision(void* self, unsigned scale) {
    auto* const rigidBody = static_cast<::nfs::car::RigidBody*>(self);
    ::nfs::NoteCollidePath(::nfs::kPathObb);
    // The census rides here because this body sees every rigid body the step
    // walks, collision or none -- see NoteBody.
    ::nfs::NoteBody(self);
    void* const holder = rigidBody->field_ec;

    // 0x006A72BC and 0x006A72D3: two refusals before anything is built.
    unsigned char* const begin = At<unsigned char*>(holder, 0x74);
    if (begin == nullptr) {
        return;
    }
    unsigned char* const bound = At<unsigned char*>(holder, 0x78);
    if (((bound - begin) >> 2) == 0) {
        return;
    }

    void* const target = *At<void**>(self, 0x78);

    unsigned char objectD[0x58];
    ::nfs::world::Construct_4048c0(objectD);
    unsigned char objectA[0xb0];
    ::nfs::car::DynamicsCollisionGeometry::ResetEntry(objectA);
    unsigned char objectC[0xb0];
    ::nfs::car::DynamicsCollisionGeometry::ResetEntry(objectC);

    // Object B is not built here: ResetSlots_68a2d0 fills it from scratch on
    // every turn of the inner loop (0x006A73DC), and nothing reads it before.
    unsigned char objectB[0x80];

    // 0x006A72FF re-reads the holder and the vector; the third refusal is on
    // that reading, not the first.
    void* const vector = Bytes(rigidBody->field_ec, 0x70);
    void** cursor = At<void**>(vector, 0x04);
    if (cursor == At<void**>(vector, 0x08)) {
        return;
    }

    void* const sentinel = Bytes(self, 0x110);

    do {
        Request request;
        request.owner = At<void*>(self, 0x104);
        request.kind = 3u;

        unsigned char packed[4];
        packed[0] = 0u;
        packed[1] = 0u;

        ::nfs::CodeAt<DrawShapeFn>(0x007640a0u)(*cursor, scale, objectC,
                                                request.cleared, packed);

        for (void* node = rigidBody->field_110; node != sentinel;
             node = At<void*>(node, 0x00)) {
            const unsigned marks = At<unsigned>(node, 0x44);
            if ((marks & 0x1u) == 0u) {
                continue;
            }
            if ((marks & 0x8u) != 0u) {
                continue;
            }
            if (!::nfs::CodeAt<TestNodeFn>(0x0068b8b0u)(node, target,
                                                            objectA)) {
                continue;
            }
            if (!::nfs::car::DynamicsCollisionGeometry::FindIntersection(objectA, objectC, objectA)) {
                continue;
            }

            // `fld [A+0xAC]; fchs; fstp [S+0x14]` -- the one narrowing the
            // original does mid-expression.
            volatile float slot = -At<float>(objectA, 0xac);
            const float weight = slot;

            ::nfs::car::ObjectCollisionInfo::Initialize(objectB);

            void* const seat = Bytes(self, 0x48);
            void** const table = *reinterpret_cast<void***>(seat);
            void* const answered =
                reinterpret_cast<AskSlotFn*>(table[1])(seat);

            At<unsigned char>(target, 0x1c) |= 0x08u;
            At<unsigned>(objectB, 0x3c) = At<unsigned>(answered, 0x08);

            At<float>(target, 0x10) =
                At<float>(objectA, 0x80) * weight + At<float>(target, 0x10);
            At<float>(target, 0x14) =
                At<float>(objectA, 0x84) * weight + At<float>(target, 0x14);
            At<float>(target, 0x18) =
                At<float>(objectA, 0x88) * weight + At<float>(target, 0x18);

            CollectionHandle handle;
            CollectionHandle::BindSurfaceOrFallback(&handle, At<Collection*>(node, 0x48));

            const unsigned char accepted =
                ::nfs::CodeAt<AskFn>(0x00698ea0u)(
                    self, &At<float>(objectA, 0x80), Bytes(objectA, 0x70),
                    objectB, objectC, request.cleared, &handle,
                    reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress()));

            HandleRelease(&handle);
            if (accepted == 0u) {
                continue;
            }

            At<unsigned char>(target, 0x1c) |= 0x04u;

            void* const message =
                ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0x88u);
            if (message != nullptr) {
                Payload payload;
                ::nfs::CopyWords(payload.word, objectB, 0x20u);
                ::nfs::CodeAt<BuildMessageFn>(0x006211d0u)(message, payload);
            }
        }

        ++cursor;
    } while (cursor != At<void**>(vector, 0x08));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006a7290, nfs::attrib::RigidBody_DoObbCollision);
NFS_DIAGNOSTIC_CODE(0x006a7290, nfs::attrib::RigidBody_DoObbCollision);
