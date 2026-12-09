#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/world/streaming/seeulator_gate.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/world.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/legacy/probe.h"
#include "core/hash.h"
#include "game/attrib/instances/attrib.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



// A run of the image between 0x00466000 and 0x0046A000, taken as it lies.
//
// Nothing binds these together but the address range: the block opens on the
// tail of the memory subsystem -- the two named pools the game builds on top
// of the general heap and the little accessors that go with them -- and then
// runs through a value noise generator, a family of three-slot interpolators
// that all share one record shape, and a handful of table accessors whose
// stride is 0x84 bytes. They are written here in one file because they were
// read in one pass, not because they belong to one subsystem.
//
// Two things about the block are worth saying up front.
//
// The pool functions reach the heap through the entry points we have already
// restored -- HeapAllocNamed, HeapFree, HeapFindFreePool -- and those go by
// name: our own jump stands at the first byte of each, so OriginalAt would
// come straight back to us rather than reach the game. The pool core itself
// (0x00465D80, 0x00465E60, 0x00465F70, 0x00464D80) is still the original's and
// stays behind OriginalAt.
//
// Four of the addresses in this range are called through OriginalAt from
// elsewhere in the tree -- freelist.cpp, forwarders.cpp, src/game/math/curves/curves.cpp and
// listlink.cpp all reach into this block. Their bodies are written below but
// their NFS_BIND_CODE lines are commented out: replacing them would turn those
// calls into calls back into our own code. Undoing that is one edit each in
// the callers, and it is not this file's business.

namespace nfs::math {
long double SineOfPackedAngle(unsigned short angle);
}  // namespace nfs::math

namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world


namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ----------------------------------------------------------------- math --

// 0x004664D0. e raised to the argument, on the x87 and nowhere else.
//
// The sequence is the textbook one: multiply by log2(e), split off the whole
// part with frndint, run the fraction through f2xm1, add one back and scale by
// the whole part. It has no C spelling that survives a compiler -- f2xm1 is
// only defined on [-1, 1] and the split is what keeps it there -- and calling
// out to a library exp would answer differently in the last bits and pull in
// a libm that is not next to the game. Retain the twelve x87 instructions
// and the original cdecl float input / unrounded ST0 reply.
long double Exp_4664d0([[maybe_unused]] float value) {
    // The float argument stays read-only; preserve caller CW and lower x87 slots.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fldl2e\n\t"
        "fmulp st(1),st\n\t"
        "fld st(0)\n\t"
        "frndint\n\t"
        "fxch st(1)\n\t"
        "fsub st,st(1)\n\t"
        "f2xm1\n\t"
        "fld1\n\t"
        "faddp st(1),st\n\t"
        "fscale\n\t"
        "fstp st(1)\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004666A0. Three words to zero. The original answers with the pointer it
// was given, so the answer is written out rather than dropped.
void* Zero3_4666a0(void* target) {
    At<unsigned>(target, 0x0) = 0;
    At<unsigned>(target, 0x4) = 0;
    At<unsigned>(target, 0x8) = 0;
    return target;
}

// 0x004666B0. Three words across, source first.
//
// The original leaves the third word in eax on the way out -- a leftover of
// the last load, not an answer anyone asks for, since nothing in the image
// calls this. It is returned rather than dropped so that the two sides agree
// on every register.
unsigned Copy3_4666b0(const void* source, void* target) {
    At<unsigned>(target, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(target, 0x4) = At<unsigned>(source, 0x4);
    const unsigned third = At<unsigned>(source, 0x8);
    At<unsigned>(target, 0x8) = third;
    return third;
}

// 0x00466910. Add three floats in place.
//
// All three of the other side's fields are loaded before the first store, so
// the call is safe on itself: a += a doubles rather than reading back what the
// first store put down.
void NFS_THISCALL AddInPlace_466910(float* self, const float* other) {
    const float x = other[0];
    const float y = other[1];
    const float z = other[2];
    self[0] = x + self[0];
    self[1] = y + self[1];
    self[2] = z + self[2];
}

// 0x00467230. Keep the debug state read; the retail destination 0x004624A0
// does not consume the report.
void NFS_THISCALL Report_467230(void*) {
    (void)Global<void* volatile>(NFS_AT(seeulatorEnabledWord));
}

// 0x004673C0. An angle out of three sines.
//
// The object and global limits are halved before the sine calls; the
// supplied angle is passed as its full incoming word. The arcsine at
// 0x0045DD10 turns the ratio back into one. Its answer is
// passed straight out: it is a sixteen-bit angle on one path and 0x10000 on
// the other, so it is carried as a full word rather than truncated.
unsigned NFS_THISCALL Angle_4673c0(void* self, [[maybe_unused]] unsigned angle) {
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        "xor eax,eax\n\t"
        "mov ax,WORD PTR [ecx+0xc4]\n\t"
        "shr ax,1\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\t"  // 0x0045DB30
        "fstp DWORD PTR [esp+0x4]\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\t"  // 0x0045DB30
        "fmul DWORD PTR [esp+0x8]\n\t"
        "xor edx,edx\n\t"
        "mov dx,WORD PTR [" NFS_ASM_AT(data_008EDF1C, +0x0, 0x008edf1c) "]\n\t"
        "shr dx,1\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "push edx\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\t"  // 0x0045DB30
        "fdivr DWORD PTR [esp+0x14]\n\t"
        "fstp DWORD PTR [esp+0x14]\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4578576) "\n\t"  // 0x0045DD10
        "add esp,0x14\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004676E0. The float at +0x08 of whatever +0x00 points at, or zero when it
// points at nothing.
float NFS_THISCALL Get_4676e0(void* self) {
    void* const held = At<void*>(self, 0x0);
    if (held == nullptr) {
        // 0x00890968 holds 0.0f.
        return 0.0f;
    }
    return At<float>(held, 0x8);
}

// 0x00467720. True when the string at +0x0C is empty, and true when there is
// no string at all.
bool NFS_THISCALL IsEmpty_467720(void* self) {
    const char* const text = At<const char*>(self, 0xc);
    if (text == nullptr) {
        return true;
    }
    return *text == '\0';
}

// 0x00467900. Where the argument falls on the range the object carries:
// origin at +0x04, reciprocal of the span at +0x0C.
float NFS_THISCALL Scale_467900(void* self, float value) {
    return (value - At<float>(self, 0x4)) * At<float>(self, 0xc);
}

// ----------------------------------------------------------- attributes --

// 0x00467D00. Point the handle at the collection the other one holds, and
// answer with the handle. An assignment written as a method.
void* NFS_THISCALL Assign_467d00(void* self, const void* source) {
    attrib::HandleSetCollection(
        static_cast<attrib::CollectionHandle*>(self),
        At<attrib::Collection*>(source, 0x4));
    return self;
}

// 0x004681B0. The same, on the handle embedded 0x98 bytes into the object.
// The original does it as a tail jump with the argument slot rewritten in
// place, so nothing comes back through here.
void NFS_THISCALL SetCollectionAt98_4681b0(void* self, const void* source) {
    attrib::HandleSetCollection(
        reinterpret_cast<attrib::CollectionHandle*>(
            static_cast<unsigned char*>(self) + 0x98),
        At<attrib::Collection*>(source, 0x4));
}

// ------------------------------------------------------------- switches --

// 0x00468380. Whether the mode word at 0x00925E90 stands at six.
bool IsMode6_468380() {
    return static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) == 6;
}

// 0x004684B0. The inverse of the flag 0x006E8DF0 reads. That address is ours,
// so it goes by name.
bool IsGlobalClear_4684b0() {
    return ::nfs::sim::SimulationWorld::UserMode() == 0;
}

// 0x004684D0. Whether the object hanging off +0x1968 reads back a positive
// number. No object is false, and so is a NaN: the original tests C0 and C3
// together, and unordered sets both.
bool NFS_THISCALL HasPositive_4684d0(void* self) {
    const void* const source = At<const void*>(self, 0x1968);
    if (source == nullptr) {
        return false;
    }
    // 0x00890968 holds 0.0f.
    return static_cast<float>(reinterpret_cast<const ::nfs::race::RaceParameters*>(source)->TimeLimit()) > 0.0f;
}

// 0x004685F0. Two of the modes out of the set, tested one after the other
// rather than as a mask.
bool IsTwoOrSix_4685f0(int mode) {
    if (mode == 2) {
        return true;
    }
    return mode == 6;
}

// ------------------------------------------------------------- geometry --

// 0x004689E0. Ask the world whether the segment between two points is clear.
//
// The whole of the frame is 0x80 bytes and every part of it is placed by hand,
// because the three things in it are read by code that is not ours and their
// sizes are only known from where they sit:
//
//   +0x00  the request, two words: a zero and a three;
//   +0x08  the segment, the two four-word points end to end;
//   +0x28  the result, built by 0x004048C0 and filled by 0x007854B0.
//
// The byte the answer comes back in is +0x51 of the result, which 0x007854B0
// clears on entry -- 0x28 + 0x51 is the 0x79 the original reads. The frame is
// laid out as one block for that reason: the offsets are the original's, not
// ours to choose.
//
// Both points get half added to their second float before they go in. The
// fourth word of each point is copied across untouched, whatever it is.
bool NFS_STDCALL Probe_4689e0([[maybe_unused]] const void* first, [[maybe_unused]] const void* second) {
    // Copy X/Z/W as raw words and raise Y at the original single store.
    // Keep the exact request/result frame and partial AL reply.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x80\n\t"
        "mov eax,DWORD PTR [esp+0x84]\n\t"
        "mov ecx,DWORD PTR [eax]\n\t"
        "mov edx,DWORD PTR [eax+0x4]\n\t"
        "mov DWORD PTR [esp+0x8],ecx\n\t"
        "mov ecx,DWORD PTR [eax+0x8]\n\t"
        "mov DWORD PTR [esp+0xc],edx\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "mov edx,DWORD PTR [eax+0xc]\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "]\n\t"
        "mov eax,DWORD PTR [esp+0x88]\n\t"
        "mov DWORD PTR [esp+0x10],ecx\n\t"
        "mov ecx,DWORD PTR [eax]\n\t"
        "fstp DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [esp+0x14],edx\n\t"
        "mov edx,DWORD PTR [eax+0x4]\n\t"
        "mov DWORD PTR [esp+0x1c],edx\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "]\n\t"
        "mov DWORD PTR [esp+0x18],ecx\n\t"
        "mov ecx,DWORD PTR [eax+0x8]\n\t"
        "mov edx,DWORD PTR [eax+0xc]\n\t"
        "mov DWORD PTR [esp+0x20],ecx\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "lea ecx,[esp+0x28]\n\t"
        "mov DWORD PTR [esp+0x24],edx\n\t"
        "call " NFS_ASM_CODE(4212928) "\n\t"  // 0x004048C0
        "push 0x3\n\t"
        "lea eax,[esp+0x2c]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x10]\n\t"
        "push ecx\n\t"
        "lea ecx,[esp+0xc]\n\t"
        "mov DWORD PTR [esp+0xc],0x0\n\t"
        "mov DWORD PTR [esp+0x10],0x3\n\t"
        "call %P[worldQuery]" "\n\t"  // 0x007854B0
        "mov al,BYTE PTR [esp+0x79]\n\t"
        "test al,al\n\t"
        "setne al\n\t"
        "add esp,0x80\n\t"
        "ret 0x8\n\t"
        ".att_syntax prefix"
        :
        : [worldQuery] "i"(&::nfs::world::WCollisionMgr::CheckSegment)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00468A90. The same question with the axes turned: each three-float point
// becomes (-y, z, x) before it goes in.
//
// The fourth word of each record is never written. The original leaves it as
// whatever the frame held, and 0x004689E0 copies it on regardless -- so it is
// left alone here too rather than zeroed, which would be a different function.
bool NFS_STDCALL ProbeFlipped_468a90([[maybe_unused]] const void* first, [[maybe_unused]] const void* second) {
    // Keep the two original 16-byte records and their unwritten W slots.
    // The raw probe call avoids C++ reads of indeterminate float values.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x20\n\t"
        "mov eax,DWORD PTR [esp+0x24]\n\t"
        "mov edx,DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [eax]\n\t"
        "fchs\n\t"
        "mov DWORD PTR [esp+0x18],eax\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "mov eax,DWORD PTR [esp+0x28]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "mov DWORD PTR [esp+0x14],edx\n\t"
        "mov edx,DWORD PTR [eax+0x8]\n\t"
        "fchs\n\t"
        "mov eax,DWORD PTR [eax]\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "mov DWORD PTR [esp+0x4],edx\n\t"
        "lea edx,[esp]\n\t"
        "mov DWORD PTR [esp+0x8],eax\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x14]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4622816) "\n\t"  // 0x004689E0
        "add esp,0x20\n\t"
        "ret 0x8\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00468E10. Two halves of one update, the first three arguments to one and
// the last three to the other, sharing the second and third.
//
// What the four words are is not visible from here: both callees take them
// straight through. They are carried as words for that reason.
void NFS_THISCALL Update_468e10(void* self, unsigned first, unsigned second,
                                unsigned third, unsigned fourth) {
    using HalfFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);
    CodeAt<HalfFn>(0x00468c50)(self, first, third, fourth);
    CodeAt<HalfFn>(0x00468d30)(self, second, third, fourth);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

// 0x00469210. Sixteen words to zero, spelled out. A loop here becomes a
// memset at -O3 and the original makes no call there.
void NFS_THISCALL Clear_469210(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
}

// 0x00469260. Turns into the sixteen-bit fixed point the game keeps angles in.
// The original tail-jumps into 0x007C4B80, so the whole of edx:eax is the
// answer and both halves are carried out.
long long ToFixed_469260(float turns) {
    // 0x00893348 holds 65536.0f.
    return static_cast<long long>(turns * 65536.0f);
}

// 0x00469280. A signed short widened into a float.
float FromShort_469280(short value) {
    return static_cast<float>(value);
}

// 0x00469330. The remainder, folded into [0, modulus).
//
// The negative side is not one subtraction but a loop: the original adds the
// modulus until the sign bit clears and only then divides, so a value below
// -modulus goes round more than once. A modulus of zero or less answers zero
// without dividing, which is what keeps the idiv off a zero divisor.
int Modulo_469330(int value, int modulus) {
    if (modulus <= 0) {
        return 0;
    }
    int folded = value;
    while (folded < 0) {
        folded += modulus;
    }
    return folded - (folded / modulus) * modulus;
}

// 0x004693A0. The middle of three, taken as max first and min second -- which
// is not the same as a clamp when the bounds cross: the third argument wins
// outright then.
int GreatestOf3(int first, int second, int third) {
    int answer = first > second ? first : second;
    if (third < answer) {
        answer = third;
    }
    return answer;
}

// ------------------------------------------------- 0x84-byte table access --

namespace {

// The table these four share: a count as a signed short at +0x14 and records
// of 0x84 bytes beginning at +0x28.
constexpr unsigned kEntryStride = 0x84;
constexpr unsigned kEntryBase = 0x28;

}  // namespace

// 0x00469850. The record at an index, or null.
//
// The bounds test is written as a clamp and a comparison rather than as two
// tests: the index is pulled into [0, count-1] and the answer is null unless
// it survived unchanged. It comes to the same thing, and it is what makes a
// count of zero answer null for index zero as well.
void* NFS_THISCALL EntryAt_469850(void* self, int index) {
    const int count = At<short>(self, 0x14);
    const int floored = index > 0 ? index : 0;
    const int clamped = count - 1 < floored ? count - 1 : floored;
    if (index != clamped) {
        return nullptr;
    }
    return static_cast<unsigned char*>(self) + kEntryBase +
           index * kEntryStride;
}

// 0x00469890. One past the last record, as an offset from the object.
int NFS_THISCALL EndOffset_469890(void* self) {
    return At<short>(self, 0x14) * static_cast<int>(kEntryStride) +
           static_cast<int>(kEntryBase);
}

// 0x004698A0. The float at +0x38 of a record, with both ends answered by a
// constant instead of a bound: below the table it is zero, at or above it is
// one.
float NFS_THISCALL ValueAt_4698a0(void* self, int index) {
    if (index < 0) {
        // 0x00890968 holds 0.0f.
        return 0.0f;
    }
    if (index >= At<short>(self, 0x14)) {
        // 0x0089096C holds 1.0f.
        return 1.0f;
    }
    return At<float>(self, kEntryBase + 0x10 + index * kEntryStride);
}

// 0x00469920. The index a record sits at, by the distance from the table.
// Signed, and it truncates toward zero, so a pointer below the table answers
// with a negative index rather than a wrapped one.
int NFS_THISCALL IndexOf_469920(void* self, const void* entry) {
    const int distance =
        static_cast<int>(static_cast<const unsigned char*>(entry) -
                         static_cast<unsigned char*>(self)) -
        static_cast<int>(kEntryBase);
    return distance / static_cast<int>(kEntryStride);
}

}  // namespace nfs::camera



NFS_BIND_CODE(0x004664d0, nfs::camera::Exp_4664d0);
NFS_DIAGNOSTIC_CODE(0x004664d0, nfs::camera::Exp_4664d0);
NFS_BIND_CODE(0x004666a0, nfs::camera::Zero3_4666a0);
NFS_DIAGNOSTIC_CODE(0x004666a0, nfs::camera::Zero3_4666a0);
NFS_BIND_CODE(0x004666b0, nfs::camera::Copy3_4666b0);
NFS_DIAGNOSTIC_CODE(0x004666b0, nfs::camera::Copy3_4666b0);
NFS_BIND_CODE(0x00466910, nfs::camera::AddInPlace_466910);
NFS_DIAGNOSTIC_CODE(0x00466910, nfs::camera::AddInPlace_466910);
NFS_BIND_CODE(0x00467230, nfs::camera::Report_467230);
NFS_DIAGNOSTIC_CODE(0x00467230, nfs::camera::Report_467230);
NFS_BIND_CODE(0x004673c0, nfs::camera::Angle_4673c0);
NFS_DIAGNOSTIC_CODE(0x004673c0, nfs::camera::Angle_4673c0);
NFS_BIND_CODE(0x004676e0, nfs::camera::Get_4676e0);
NFS_DIAGNOSTIC_CODE(0x004676e0, nfs::camera::Get_4676e0);
NFS_BIND_CODE(0x00467720, nfs::camera::IsEmpty_467720);
NFS_DIAGNOSTIC_CODE(0x00467720, nfs::camera::IsEmpty_467720);
NFS_BIND_CODE(0x00467900, nfs::camera::Scale_467900);
NFS_DIAGNOSTIC_CODE(0x00467900, nfs::camera::Scale_467900);
NFS_BIND_CODE(0x00467d00, nfs::camera::Assign_467d00);
NFS_DIAGNOSTIC_CODE(0x00467d00, nfs::camera::Assign_467d00);
NFS_BIND_CODE(0x004681b0, nfs::camera::SetCollectionAt98_4681b0);
NFS_DIAGNOSTIC_CODE(0x004681b0, nfs::camera::SetCollectionAt98_4681b0);
NFS_BIND_CODE(0x00468380, nfs::camera::IsMode6_468380);
NFS_DIAGNOSTIC_CODE(0x00468380, nfs::camera::IsMode6_468380);
NFS_BIND_CODE(0x004684b0, nfs::camera::IsGlobalClear_4684b0);
NFS_DIAGNOSTIC_CODE(0x004684b0, nfs::camera::IsGlobalClear_4684b0);
NFS_BIND_CODE(0x004684d0, nfs::camera::HasPositive_4684d0);
NFS_DIAGNOSTIC_CODE(0x004684d0, nfs::camera::HasPositive_4684d0);
NFS_BIND_CODE(0x004685f0, nfs::camera::IsTwoOrSix_4685f0);
NFS_DIAGNOSTIC_CODE(0x004685f0, nfs::camera::IsTwoOrSix_4685f0);
NFS_BIND_CODE(0x004689e0, nfs::camera::Probe_4689e0);
NFS_DIAGNOSTIC_CODE(0x004689e0, nfs::camera::Probe_4689e0);
NFS_BIND_CODE(0x00468a90, nfs::camera::ProbeFlipped_468a90);
NFS_DIAGNOSTIC_CODE(0x00468a90, nfs::camera::ProbeFlipped_468a90);
NFS_BIND_CODE(0x00468e10, nfs::camera::Update_468e10);
NFS_DIAGNOSTIC_CODE(0x00468e10, nfs::camera::Update_468e10);
NFS_BIND_CODE(0x00469210, nfs::camera::Clear_469210);
NFS_DIAGNOSTIC_CODE(0x00469210, nfs::camera::Clear_469210);
NFS_BIND_CODE(0x00469260, nfs::camera::ToFixed_469260);
NFS_DIAGNOSTIC_CODE(0x00469260, nfs::camera::ToFixed_469260);
NFS_BIND_CODE(0x00469280, nfs::camera::FromShort_469280);
NFS_DIAGNOSTIC_CODE(0x00469280, nfs::camera::FromShort_469280);
NFS_BIND_CODE(0x00469330, nfs::camera::Modulo_469330);
NFS_DIAGNOSTIC_CODE(0x00469330, nfs::camera::Modulo_469330);
NFS_BIND_CODE(0x004693a0, nfs::camera::GreatestOf3);
NFS_DIAGNOSTIC_CODE(0x004693a0, nfs::camera::GreatestOf3);
NFS_BIND_CODE(0x00469850, nfs::camera::EntryAt_469850);
NFS_DIAGNOSTIC_CODE(0x00469850, nfs::camera::EntryAt_469850);
NFS_BIND_CODE(0x00469890, nfs::camera::EndOffset_469890);
NFS_DIAGNOSTIC_CODE(0x00469890, nfs::camera::EndOffset_469890);
NFS_BIND_CODE(0x004698a0, nfs::camera::ValueAt_4698a0);
NFS_DIAGNOSTIC_CODE(0x004698a0, nfs::camera::ValueAt_4698a0);
NFS_BIND_CODE(0x00469920, nfs::camera::IndexOf_469920);
NFS_DIAGNOSTIC_CODE(0x00469920, nfs::camera::IndexOf_469920);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x00402090, nfs::camera::GreatestOf3);
NFS_DIAGNOSTIC_CODE(0x00402090, nfs::camera::GreatestOf3);
NFS_BIND_CODE(0x00821b95, nfs::camera::Zero3_4666a0);
NFS_DIAGNOSTIC_CODE(0x00821b95, nfs::camera::Zero3_4666a0);
NFS_BIND_CODE(0x0048d770, nfs::camera::Copy3_4666b0);
NFS_DIAGNOSTIC_CODE(0x0048d770, nfs::camera::Copy3_4666b0);
