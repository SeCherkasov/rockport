#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/physics/physicsobject.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/vehicles/pvehicle.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
unsigned* RBComplexParams_TypeName(unsigned* out);
}  // namespace nfs::message



// Step, zPhysics.obj.

// 0x00685240 -- rebuilds the ten parameter objects that hang off a vehicle
// record, then drops six of them again.
//
// The body opens with a guard the rest of it depends on: `mov al,[esi+0x48];
// cmp al,bl; jne <epilogue>` with `xor ebx,ebx` above it, so the whole
// function is skipped whenever that byte stands.
//
// What it prepares before the ten blocks:
//
//   * the optional object at +0xF4 is asked its measure through vtable slot
//     0x1C and the answer, which arrives on the register stack at full width,
//     is narrowed into the float field at +0x14C by the `fstp DWORD PTR
//     [esi+0x14c]` that follows the call;
//   * three signed sixteen-bit sizes sixteen bytes into the record at +0x178
//     are widened with `fild`, scaled by `ds:0x00890D60` (0.001) and stored as
//     float words -- one `fstp DWORD` each, which is the rounding the frame
//     slots carry into the call below;
//   * a flag word, chosen by the `jmp DWORD PTR [ecx*4+0x685780]` switch on
//     the word at +0x140. The table is three targets deep and is reached
//     through the byte index at 0x0068578C, which holds 00 02 01 00 02 02 00:
//     selectors 0, 3 and 6 leave the flag at zero, selector 2 sets 0x80, and
//     selectors 1, 4, 5 and -- through the `ja` above the table -- everything
//     past 6 set 0x40. Both tables were read out of the image rather than
//     guessed from the addresses that follow the switch;
//   * a three-word vector from 0x006E8F50 (cdecl, six stack words, bare
//     `ret`), which takes the word at +0x38 of the object at +0xD8 as a mass,
//     the three scaled sizes, and that object again as a scale triple. The
//     original copies its answer out of the returned temporary with three
//     integer moves, which is what is done here.
//
// Each of the ten blocks is then the same three steps: 0x0067F0D0 (thiscall,
// `ret 0x8`) leaves one word in a frame slot for a descriptor global, the
// third word of that same descriptor becomes the first half of a two-word pair
// whose second half is the mass read above, and 0x00684BB0 (thiscall, `ret
// 0x18`, six stack words) is given the pair, the slot, and a four-word key.
//
// Five of the blocks fill the key from a `<Type>::TypeName` body -- 0x00668650
// RBComplexParams, 0x006687D0 EngineParams, 0x00668750 SuspensionParams,
// 0x00668850 DamageParams, 0x006685D0 AIParams, all cdecl with one stack word
// and a bare `ret`, all writing a hash through that word and answering it back
// in eax. The key MSVC builds for them is {hash, 0xA6B47FAC, &object}, where
// the object is the temporary the hash was written into; for RBComplexParams
// that temporary carries 0x38 bytes of further fields, for the other four it
// is the three-word head alone.
//
// The other five blocks pass a key of three zero words.
//
// The sixth outgoing word is the one place this file does not match the
// original bit for bit, and it is worth saying exactly why. 0x00684BB0 takes
// six stack words but MSVC writes only five of them: in the TypeName blocks
// the sixth slot is the argument of the preceding cdecl `TypeName` call, which
// nothing cleaned off, and it happens to hold the same `&object` the key's
// third word holds; in the zero blocks MSVC allocates the slot with `sub
// esp,0x10` and writes three zeros into it, leaving the sixth word whatever
// the previous call left on the stack. The TypeName case is reproduced as
// written -- `&object` twice; the zero case is given a null, because an
// indeterminate value cannot be written in C++ at -O3 without inviting the
// optimiser to do as it likes with it.
//
// That deviation is safe, and the disassembler says so: 0x00684BB0 never reads
// the six words, it only takes their address (`lea edx,[esp+0x30]`) into the
// first word of a four-word record, and hands the record to 0x006846A0. That
// one walks the registry at `ds:0x0092C660` and calls the factory in a node's
// second word. The registry is built by fifty static initialisers naming seven
// distinct factories (0x0043B4C0, 0x0043CEB0, 0x0043CF40, 0x0043D2C0,
// 0x0043D400, 0x0043D470, 0x0043F040); every one of them forwards the record
// to a constructor, every constructor forwards it further, and the whole chain
// -- 0x0043B340, 0x0043B1C0, 0x0043ADA0, 0x0043CFF0, 0x0043D270, 0x0043D330,
// 0x0043B0D0, 0x0043EF70, 0x0043A9A0, 0x00677480 -- reads the record only at
// +4, until 0x006717F0 reads +4, +8 and +0xC. The first word, the one that
// carries the address of the six, is read nowhere.
//
// The six closing calls to 0x00684A80 (thiscall, `ret 0x4`) reuse the same
// pair, one descriptor third-word at a time, for the blocks built from
// 0x0092C5D8, 0x009261B0, 0x0092C650, 0x0092C598, 0x0092C610 and 0x0092C5C8.

namespace nfs::hash {
namespace {

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

void* const* VtableOf(void* self) {
    return *static_cast<void* const* const*>(self);
}

// The tag every non-empty key carries; the original keeps it in edi for the
// whole body (`mov edi,0xa6b47fac` at 0x00685412).
constexpr unsigned kTag = 0xa6b47facu;

// The head of every key: the hash a TypeName body writes, the tag, and the
// address of the object the hash was written into.
struct Key {
    unsigned hash;
    unsigned tag;
    const void* owner;
};

// The object RBComplexParams is given. The first three words are the same head
// as above; the rest is what the original writes at 0x0068538C..0x0068540B.
// The word at +0xC is left alone on purpose -- the original never writes it
// and nothing reads it.
struct ComplexPayload {
    unsigned hash;          // +0x00
    unsigned tag;           // +0x04
    const void* owner;      // +0x08
    unsigned untouched;     // +0x0C
    void* first;            // +0x10  the first stack argument
    const void* zeros;      // +0x14
    const void* marker;     // +0x18  0x008A2FB4
    void* second;           // +0x1C  the second stack argument
    unsigned mass;          // +0x20
    const void* inertia;    // +0x24
    const void* axes;       // +0x28
    unsigned char stands;   // +0x2C
    void* source;           // +0x30  the record at +0x178
    unsigned flag;          // +0x34
};

// 0x0067F0D0 -- thiscall, `ret 0x8`; `mov ebp,[esp+0x44]` is the descriptor
// and `mov eax,[esp+0x48]` the slot it writes one word into.
using LookUpFn = void NFS_THISCALL(void* self, unsigned* slot,
                                   const void* descriptor);

// 0x00684BB0 -- thiscall, `ret 0x18`: two pointers and a four-word key.
using CreateFn = void NFS_THISCALL(void* self, const void* pair,
                                   const unsigned* slot, unsigned hash,
                                   unsigned tag, const void* owner,
                                   const void* alias);

// The five TypeName bodies -- cdecl, one stack word, bare `ret`; each writes
// its hash through the word and answers it.
using TypeNameFn = unsigned*(unsigned* out);

// 0x006E8F50 -- cdecl, six stack words, bare `ret`. The mass word is only
// copied along, so it travels as the word it is; the three sizes were rounded
// to float by the stores above and travel as floats.
using InertiaFn = unsigned*(unsigned* out, unsigned mass, float first,
                            float second, float third, const void* scale);

// The virtual at slot 0x1C, reached by two dereferences (`mov eax,[ecx]; call
// [eax+0x1c]`), so a real vtable with the object in ecx. Its answer stays on
// the register stack until the caller narrows it.
using MeasureFn = long double NFS_THISCALL(void* self);

void LookUp(void* self, unsigned* slot, unsigned descriptor) {
    ::nfs::CodeAt<LookUpFn>(0x0067f0d0u)(
        self, slot, reinterpret_cast<const void*>(descriptor));
}

void CreateEmpty(void* self, unsigned* pair, const unsigned* slot,
                 unsigned third) {
    pair[0] = Global<const unsigned>(third);
    ::nfs::CodeAt<CreateFn>(0x00684bb0u)(self, pair, slot, 0u, 0u, nullptr,
                                         nullptr);
}

void CreateNamed(void* self, unsigned* pair, const unsigned* slot,
                 unsigned third, unsigned typeName) {
    pair[0] = Global<const unsigned>(third);
    Key key;
    ::nfs::CodeAt<TypeNameFn>(typeName)(&key.hash);
    key.tag = kTag;
    key.owner = &key;
    ::nfs::CodeAt<CreateFn>(0x00684bb0u)(self, pair, slot, key.hash, key.tag,
                                         key.owner, key.owner);
}

void Drop(void* self, unsigned* pair, unsigned third) {
    pair[0] = Global<const unsigned>(third);
    static_cast<::nfs::car::PhysicsObject*>(self)->ResetBehavior(pair);
}

}  // namespace

// 0x00685240, 1344 bytes. thiscall, `ret 0x8`: `mov esi,ecx` in the prologue
// and two stack words the callee takes off itself.
void NFS_THISCALL Step_685240(void* self, void* first, void* second) {
    auto* const pvehicle = static_cast<::nfs::car::PVehicle*>(self);
    if (pvehicle->field_48 != 0) {
        return;
    }

    void* const measured = pvehicle->field_f4;
    if (measured != nullptr) {
        const long double wide =
            reinterpret_cast<MeasureFn*>(VtableOf(measured)[7])(measured);
        Field<float>(self, 0x14cu) = static_cast<float>(wide);
    }

    void* const source = At<void*>(self, 0x178u);
    const void* const sizes =
        static_cast<const unsigned char*>(source) + 0x10;

    unsigned zeros[3];
    zeros[0] = 0u;
    zeros[1] = 0u;
    zeros[2] = 0u;

    // Each product leaves the register stack through one `fstp DWORD`, so each
    // one is rounded through a slot of its own.
    float axes[3];
    volatile float narrowed;
    narrowed = static_cast<float>(static_cast<long double>(At<short>(sizes, 0u)) *
                                  Constant(NFS_AT(earlySharedFloat0p001)));
    axes[0] = narrowed;
    narrowed = static_cast<float>(static_cast<long double>(At<short>(sizes, 2u)) *
                                  Constant(NFS_AT(earlySharedFloat0p001)));
    axes[1] = narrowed;
    narrowed = static_cast<float>(static_cast<long double>(At<short>(sizes, 4u)) *
                                  Constant(NFS_AT(earlySharedFloat0p001)));
    axes[2] = narrowed;

    unsigned flag = 0u;
    switch (pvehicle->driverClass) {
        case 0u:
        case 3u:
        case 6u:
            flag = 0u;
            break;
        case 2u:
            flag = 0x80u;
            break;
        case 1u:
        case 4u:
        case 5u:
        default:
            flag = 0x40u;
            break;
    }

    void* const node = pvehicle->field_d8;
    const unsigned mass = At<unsigned>(node, 0x38u);

    unsigned returned[3];
    ::nfs::CodeAt<InertiaFn>(0x006e8f50u)(returned, mass, axes[0], axes[1],
                                          axes[2], node);

    unsigned inertia[3];
    inertia[0] = returned[0];
    inertia[1] = returned[1];
    inertia[2] = returned[2];

    // The two-word pair every block hands to 0x00684BB0; its second word is
    // written once here and read by all sixteen calls that follow.
    unsigned pair[2];
    pair[1] = mass;

    unsigned slots[10];

    // 1 -- RBComplexParams, the one block whose object carries fields.
    LookUp(self, &slots[0], NFS_AT(bss_0092C5D8));
    pair[0] = Global<const unsigned>(NFS_AT(bss_0092C5E0));
    ComplexPayload payload;
    ::nfs::Named<TypeNameFn>(&::nfs::message::RBComplexParams_TypeName)(&payload.hash);
    payload.first = first;
    payload.owner = &payload;
    payload.second = second;
    payload.mass = pair[1];
    payload.zeros = zeros;
    payload.flag = flag;
    payload.inertia = inertia;
    payload.axes = axes;
    payload.marker = ::nfs::math::vectorConstants.zeroVector;
    payload.stands = 1u;
    payload.source = source;
    payload.tag = kTag;
    ::nfs::CodeAt<CreateFn>(0x00684bb0u)(self, pair, &slots[0], payload.hash,
                                         payload.tag, payload.owner,
                                         payload.owner);

    // 2
    LookUp(self, &slots[1], NFS_AT(bss_009261B0));
    CreateEmpty(self, pair, &slots[1], NFS_AT(bss_009261B8));

    // 3 -- EngineParams.
    LookUp(self, &slots[2], NFS_AT(bss_0092C598));
    CreateNamed(self, pair, &slots[2], NFS_AT(bss_0092C5A0), CodeAddress(0x006687d0u));

    // 4 -- SuspensionParams.
    LookUp(self, &slots[3], NFS_AT(bss_0092C650));
    CreateNamed(self, pair, &slots[3], NFS_AT(bss_0092C658), CodeAddress(0x00668750u));

    // 5 -- DamageParams.
    LookUp(self, &slots[4], NFS_AT(bss_0092C610));
    CreateNamed(self, pair, &slots[4], NFS_AT(bss_0092C618), CodeAddress(0x00668850u));

    // 6
    LookUp(self, &slots[5], NFS_AT(bss_0092C588));
    CreateEmpty(self, pair, &slots[5], NFS_AT(bss_0092C590));

    // 7
    LookUp(self, &slots[6], NFS_AT(bss_0092C560));
    CreateEmpty(self, pair, &slots[6], NFS_AT(bss_0092C568));

    // 8 -- AIParams.
    LookUp(self, &slots[7], NFS_AT(bss_0092C5E8));
    CreateNamed(self, pair, &slots[7], NFS_AT(bss_0092C5F0), CodeAddress(0x006685d0u));

    // 9
    LookUp(self, &slots[8], NFS_AT(bss_0092C5C8));
    CreateEmpty(self, pair, &slots[8], NFS_AT(bss_0092C5D0));

    // 10
    LookUp(self, &slots[9], NFS_AT(bss_00926188));
    CreateEmpty(self, pair, &slots[9], NFS_AT(bss_00926190));

    Drop(self, pair, NFS_AT(bss_0092C5E0));
    Drop(self, pair, NFS_AT(bss_009261B8));
    Drop(self, pair, NFS_AT(bss_0092C658));
    Drop(self, pair, NFS_AT(bss_0092C5A0));
    Drop(self, pair, NFS_AT(bss_0092C618));
    Drop(self, pair, NFS_AT(bss_0092C5D0));
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x00685240, nfs::hash::Step_685240);
NFS_DIAGNOSTIC_CODE(0x00685240, nfs::hash::Step_685240);
