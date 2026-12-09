#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The smallest functions MSVC left behind, by shape.
//
// A little under a thousand of them, in seventy shapes. Every one is a leaf:
// no calls, no branches, no globals, five to forty bytes, ending in a `ret`
// that says how many arguments it took. They are what a header full of
// one-line members compiles to when nothing is inlined — iterators stepping
// over arrays of four, eight, sixteen and twenty bytes, nodes spliced into
// and out of rings, small aggregates copied field by field, and a handful of
// members that answer with a constant.
//
// Grouping them by shape is not a shortcut, it is what they are: the same
// template body instantiated over and over, folded by nothing. Each shape is
// written here once and registered at every address that carries it, which is
// why the addresses of one shape run across the whole image.
//
// Two things about them are worth stating because they decide the
// declarations below.
//
// The convention follows from the code, not from the name of anything. A
// function that reads ecx before writing it takes `this` there and is
// NFS_THISCALL; one that does not but still cleans its own arguments is
// NFS_STDCALL; one that cleans nothing is cdecl. Where an argument is taken
// and never read it is left unnamed rather than dropped — dropping it would
// change how much comes off the stack, which is the one thing that must not
// change.
//
// What is in eax at the `ret` is the return value, and it is not always the
// object. Several of these leave a zero there, or the argument they were
// handed, or the address they just computed. The declarations say which, and
// the ones that leave eax alone return void.

namespace nfs::stl {
namespace {

// A field at a byte offset, for the shapes whose offsets are not a plain
// index into an array of words.
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 29 копий, по 18 байт.
// The iterator holds one address and steps by elements of four bytes.
unsigned* NFS_THISCALL AdvanceBy4(unsigned* self, int count) {
    *self += static_cast<unsigned>(count) * 4;
    return self;
}

// 29 копий, по 18 байт.
// The same step, but the iterator is not moved: the answer goes to the
// hidden pointer MSVC passes for a return by value, and that pointer is what
// comes back in eax.
unsigned* NFS_THISCALL PlusBy4(const unsigned* self, unsigned* result,
                               int count) {
    *result = *self + static_cast<unsigned>(count) * 4;
    return result;
}

// 56 копий, по 9 байт.
// A step along a chain whose first word is the successor.
void** NFS_THISCALL StepThroughLink(void** self) {
    *self = *static_cast<void**>(*self);
    return self;
}

// 99 копий, по 5 байт.
// Two arguments taken and nothing done with them. The object comes back.
void* NFS_THISCALL ReturnSelf(void* self, unsigned, unsigned) { return self; }

// 40 копий, по 12 байт.
// Three words after the first are cleared. What comes back is zero, not the
// object: the register the answer would live in is what the clearing used.
unsigned NFS_THISCALL ClearThreeAfterFirst(unsigned* self) {
    self[1] = 0;
    self[2] = 0;
    self[3] = 0;
    return 0;
}

// 17 копий, по 27 байт.
// Two words stored as given and a third read through the pointer it arrived
// as.
unsigned* NFS_THISCALL StoreTwoAndDeref(unsigned* self, unsigned first,
                                        unsigned second,
                                        const unsigned* third) {
    self[0] = first;
    self[1] = second;
    self[2] = *third;
    return self;
}

// 42 копий, по 10 байт.
// Base plus index, four bytes to the element. The base is at +0x04 and the
// index at +0x0C.
void* NFS_THISCALL SlotAt4(const unsigned* self) {
    return reinterpret_cast<unsigned char*>(self[1]) + self[3] * 4;
}

// 27 копий, по 15 байт.
unsigned* NFS_THISCALL CopySecondWord(unsigned* self, const unsigned* source) {
    self[1] = source[1];
    return self;
}

// 25 копий, по 15 байт.
// Post-increment along the same chain: the caller is handed the old node and
// the object keeps the successor. The unnamed argument is the dummy int of
// the postfix form.
unsigned* NFS_THISCALL PostStepLink(unsigned* self, unsigned* result, int) {
    const unsigned node = *self;
    *self = *reinterpret_cast<const unsigned*>(node);
    *result = node;
    return result;
}

// 20 копий, по 18 байт.
unsigned* NFS_THISCALL StoreTwo(unsigned* self, unsigned first,
                                unsigned second) {
    self[0] = first;
    self[1] = second;
    return self;
}

// 20 копий, по 18 байт.
// The same as AdvanceBy4 with eight-byte elements, written as a free function
// with the object as its first argument.
unsigned* AdvanceCellBy8(unsigned* self, int count) {
    *self += static_cast<unsigned>(count) * 8;
    return self;
}

// 21 копий, по 16 байт.
// The node the first word points at is taken out of its ring — its successor
// is at +0x00 and its predecessor at +0x04 — and the answer is that node four
// bytes back.
void* NFS_THISCALL UnlinkLinkedBack4(const unsigned* self) {
    unsigned* const node = reinterpret_cast<unsigned*>(*self);
    reinterpret_cast<unsigned*>(node[1])[0] = node[0];
    reinterpret_cast<unsigned*>(node[0])[1] = node[1];
    return reinterpret_cast<unsigned char*>(node) - 4;
}

// 25 копий, по 13 байт.
// How many four-byte elements one address is past the one at +0x04.
int NFS_THISCALL DistanceFrom4(const unsigned* self, unsigned position) {
    return static_cast<int>(position - self[1]) >> 2;
}

// 17 копий, по 19 байт.
// One node spliced in ahead of the one the object points at.
unsigned* NFS_THISCALL LinkBefore(unsigned* self, unsigned* node) {
    unsigned* const head = reinterpret_cast<unsigned*>(*self);
    *self = reinterpret_cast<unsigned>(node);
    head[1] = reinterpret_cast<unsigned>(node);
    node[1] = reinterpret_cast<unsigned>(self);
    node[0] = reinterpret_cast<unsigned>(head);
    return node;
}

// 17 копий, по 19 байт.
unsigned* NFS_THISCALL CopyTwoWords(unsigned* self, const unsigned* source) {
    self[0] = source[0];
    self[1] = source[1];
    return self;
}

// 11 копий, по 25 байт.
unsigned* NFS_THISCALL CopyThreeWords(unsigned* self, const unsigned* source) {
    self[0] = source[0];
    self[1] = source[1];
    self[2] = source[2];
    return self;
}

// 21 копий, по 13 байт.
// The object is itself the node: it is taken out of its ring and given back.
unsigned* NFS_THISCALL UnlinkSelf(unsigned* self) {
    reinterpret_cast<unsigned*>(self[1])[0] = self[0];
    reinterpret_cast<unsigned*>(self[0])[1] = self[1];
    return self;
}

// 44 копий, по 6 байт.
// The subobject sixteen bytes in. Two arguments are taken and neither is
// read.
void* NFS_THISCALL SelfPlus16(void* self, unsigned, unsigned) {
    return static_cast<unsigned char*>(self) + 0x10;
}

// 8 копий, по 32 байт.
unsigned* NFS_THISCALL StoreFour(unsigned* self, unsigned first,
                                 unsigned second, unsigned third,
                                 unsigned fourth) {
    self[0] = first;
    self[1] = second;
    self[2] = third;
    self[3] = fourth;
    return self;
}

// 14 копий, по 16 байт.
unsigned* NFS_THISCALL ClearTwo(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
    return self;
}

// 17 копий, по 13 байт.
// The element at an index counted off the base at +0x04.
void* NFS_THISCALL SlotAtIndex4(const unsigned* self, int index) {
    return reinterpret_cast<unsigned char*>(self[1]) + index * 4;
}

// 7 копий, по 31 байт.
unsigned* NFS_THISCALL CopyFourWords(unsigned* self, const unsigned* source) {
    self[0] = source[0];
    self[1] = source[1];
    self[2] = source[2];
    self[3] = source[3];
    return self;
}

// 34 копии по 6 байт со слагаемым 4, и ещё 38, найденных проверкой форм,
// у которых слагаемое своё — от -44 до 48.
// The first word of the object, moved by a constant. The constant is the one
// the instruction carries; nothing here knows what it counts. It is added
// unsigned because that is the addition the original performs: `add DWORD PTR
// [eax],K` wraps, and a negative K reaches it as the same bits either way.
template <int Delta>
unsigned* NFS_THISCALL StepBy(unsigned* self) {
    *self += static_cast<unsigned>(Delta);
    return self;
}

// 82 копии по 5 байт.
// One argument taken and nothing done with it. The object comes back. This is
// not `ReturnSelf` above: that one is `ret 8` and takes two.
void* NFS_THISCALL ReturnSelfOneArg(void* self, unsigned) { return self; }

// 14 копий, по 13 байт.
unsigned* NFS_THISCALL ClearThree(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
    self[2] = 0;
    return self;
}

// 7 копий, по 25 байт.
unsigned* NFS_THISCALL StoreThree(unsigned* self, unsigned first,
                                  unsigned second, unsigned third) {
    self[0] = first;
    self[1] = second;
    self[2] = third;
    return self;
}

// 19 копий, по 9 байт.
// The word is stored and handed straight back; the object is not.
unsigned NFS_THISCALL StoreFirstWord(unsigned* self, unsigned value) {
    *self = value;
    return value;
}

// 29 копий, по 5 байт.
unsigned ReturnSecondArgument(unsigned, unsigned second) { return second; }

// 8 копий, по 18 байт.
unsigned* NFS_THISCALL AdvanceBy8(unsigned* self, int count) {
    *self += static_cast<unsigned>(count) * 8;
    return self;
}

// 9 копий, по 16 байт.
// Post-increment over four-byte elements.
unsigned* NFS_THISCALL PostStep4(unsigned* self, unsigned* result, int) {
    const unsigned old = *self;
    *self = old + 4;
    *result = old;
    return result;
}

// 7 копий, по 18 байт.
unsigned* NFS_THISCALL PlusBy8(const unsigned* self, unsigned* result,
                               int count) {
    *result = *self + static_cast<unsigned>(count) * 8;
    return result;
}

// 6 копий, по 20 байт.
// The node arrives as an argument rather than as the object.
void* NFS_STDCALL UnlinkNodeBack4(unsigned* node) {
    reinterpret_cast<unsigned*>(node[1])[0] = node[0];
    reinterpret_cast<unsigned*>(node[0])[1] = node[1];
    return reinterpret_cast<unsigned char*>(node) - 4;
}

// 7 копий, по 16 байт.
unsigned* NFS_THISCALL ClearFour(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
    self[2] = 0;
    self[3] = 0;
    return self;
}

// 6 копий, по 18 байт.
unsigned* AdvanceCellBy4(unsigned* self, int count) {
    *self += static_cast<unsigned>(count) * 4;
    return self;
}

// 21 копий, по 5 байт.
unsigned NFS_THISCALL ReturnZero(void* /*self*/, unsigned) { return 0; }

// 8 копий, по 13 байт.
int NFS_THISCALL DistanceFrom8(const unsigned* self, unsigned position) {
    return static_cast<int>(position - self[1]) >> 3;
}

// 7 копий, по 14 байт.
// The node at +0x04 is taken out of its ring and handed back.
unsigned* NFS_THISCALL UnlinkSecondWord(const unsigned* self) {
    unsigned* const node = reinterpret_cast<unsigned*>(self[1]);
    reinterpret_cast<unsigned*>(node[1])[0] = node[0];
    reinterpret_cast<unsigned*>(node[0])[1] = node[1];
    return node;
}

// 3 копий, по 32 байт.
unsigned* NFS_THISCALL StoreThreeAndZero(unsigned* self, unsigned first,
                                         unsigned second, unsigned third) {
    self[0] = first;
    self[1] = second;
    self[2] = third;
    self[3] = 0;
    return self;
}

// 4 копий, по 24 байт.
// Three words cleared and a fourth set to an address in .rdata.
unsigned* NFS_STDCALL ClearThreeAndTag(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
    self[2] = 0;
    self[3] = NFS_AT(sharedZeroSentinel);
    return self;
}

// 6 копий, по 16 байт.
unsigned* NFS_THISCALL PostStep8(unsigned* self, unsigned* result, int) {
    const unsigned old = *self;
    *self = old + 8;
    *result = old;
    return result;
}

// 4 копий, по 24 байт.
unsigned* NFS_THISCALL MinusBy4(const unsigned* self, unsigned* result,
                                int count) {
    *result = *self - static_cast<unsigned>(count) * 4;
    return result;
}

// 6 копий, по 16 байт.
void* NFS_THISCALL UnlinkLinkedBack16(const unsigned* self) {
    unsigned* const node = reinterpret_cast<unsigned*>(*self);
    reinterpret_cast<unsigned*>(node[1])[0] = node[0];
    reinterpret_cast<unsigned*>(node[0])[1] = node[1];
    return reinterpret_cast<unsigned char*>(node) - 0x10;
}

// 5 копий, по 19 байт.
unsigned* NFS_THISCALL ClearFive(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
    self[2] = 0;
    self[3] = 0;
    self[4] = 0;
    return self;
}

// 3 копий, по 31 байт.
// Four words moved from the first argument to the second. The last word read
// is what stays in the answer register.
unsigned CopyFourWordsOut(const unsigned* source, unsigned* target) {
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
    target[3] = source[3];
    return source[3];
}

// 18 копий, по 5 байт.
// Only the low byte of the answer is cleared, which is all a bool is read
// from.
bool NFS_STDCALL ReturnFalse(unsigned) { return false; }

// 5 копий, по 17 байт.
unsigned* NFS_THISCALL ClearFourAfterFirst(unsigned* self) {
    self[1] = 0;
    self[2] = 0;
    self[3] = 0;
    self[4] = 0;
    return self;
}

// 4 копий, по 20 байт.
// The low bits of a positive number, as many of them as the byte at +0x10
// asks for.
unsigned NFS_THISCALL MaskFromWidth(const unsigned char* self) {
    return 0x7fffffffu >> (0x1fu - self[0x10]);
}

// 8 копий, по 10 байт.
void* NFS_THISCALL SlotAt8(const unsigned* self) {
    return reinterpret_cast<unsigned char*>(self[1]) + self[3] * 8;
}

// 4 копий, по 20 байт.
// The step backwards is spelled out as a negation and a shift, not as a
// subtraction, which is what the original does with it.
unsigned* NFS_THISCALL RetreatBy4(unsigned* self, int count) {
    *self += static_cast<unsigned>(-count) * 4;
    return self;
}

// 4 копий, по 20 байт.
void* NFS_STDCALL UnlinkNodeBack16(unsigned* node) {
    reinterpret_cast<unsigned*>(node[1])[0] = node[0];
    reinterpret_cast<unsigned*>(node[0])[1] = node[1];
    return reinterpret_cast<unsigned char*>(node) - 0x10;
}

// 2 копий, по 39 байт.
// Three words taken out of the source, which is then emptied and pointed at
// itself. The source is what comes back.
unsigned* NFS_THISCALL TakeThreeAndReset(unsigned* self, unsigned* source) {
    self[0] = source[0];
    self[1] = source[1];
    self[2] = source[2];
    source[0] = 0;
    source[1] = 0;
    source[2] = reinterpret_cast<unsigned>(source);
    return source;
}

// 4 копий, по 18 байт.
unsigned* AdvanceCellBy16(unsigned* self, int count) {
    *self += static_cast<unsigned>(count) * 16;
    return self;
}

// 12 копий, по 6 байт.
unsigned NFS_STDCALL CARSFX_Siren_GetController(unsigned) { return 0xffffffffu; }

// 3 копий, по 24 байт.
unsigned* NFS_THISCALL MinusBy8(const unsigned* self, unsigned* result,
                                int count) {
    *result = *self - static_cast<unsigned>(count) * 8;
    return result;
}

// 9 копий, по 8 байт.
unsigned NFS_STDCALL ReturnTwenty(unsigned) { return 0x14u; }

// 9 копий, по 8 байт.
unsigned NFS_STDCALL ReturnEight(unsigned) { return 0x8u; }

// 6 копий, по 12 байт.
unsigned* NFS_THISCALL StoreSecondWord(unsigned* self, unsigned value) {
    self[1] = value;
    return self;
}

// 4 копий, по 18 байт.
unsigned* NFS_THISCALL StoreFirstAndOne(unsigned* self, unsigned value) {
    self[0] = value;
    self[1] = 1;
    return self;
}

// 5 копий, по 14 байт.
// The same two words as ClearTwo, without the object coming back.
void NFS_THISCALL ClearTwoNoAnswer(unsigned* self) {
    self[0] = 0;
    self[1] = 0;
}

// 7 копий, по 10 байт.
bool NFS_THISCALL FirstWordSet(const unsigned* self) { return self[0] != 0; }

// 5 копий, по 14 байт.
unsigned* NFS_THISCALL UnlinkSelfBack4(unsigned* self) {
    reinterpret_cast<unsigned*>(self[1])[0] = self[0];
    reinterpret_cast<unsigned*>(self[0])[1] = self[1];
    return self - 1;
}

// 2 копий, по 34 байт.
// How many twenty-byte elements lie between two addresses, added to a counter
// the caller passes last. The division is the multiply-and-shift MSVC emits
// for a signed constant divisor, and rounds toward zero as C does.
unsigned* AddDistance20(unsigned first, unsigned last, unsigned* total) {
    *total += static_cast<unsigned>(static_cast<int>(last - first) / 20);
    return total;
}

// 2 копий, по 33 байт.
// Three words scattered over a large object, read out of a small one.
unsigned NFS_THISCALL StoreThreeWideFrom(void* self, const unsigned* source) {
    At<unsigned>(self, 0x94) = source[0];
    At<unsigned>(self, 0xc0) = source[1];
    At<unsigned>(self, 0xec) = source[2];
    return source[2];
}

// 2 копий, по 33 байт.
unsigned NFS_THISCALL StoreThreeWide(void* self, unsigned first,
                                     unsigned second, unsigned third) {
    At<unsigned>(self, 0x94) = first;
    At<unsigned>(self, 0xc0) = second;
    At<unsigned>(self, 0xec) = third;
    return third;
}

// 2 копий, по 33 байт.
// One word set to all ones and eight more cleared, one of them a byte. The
// answer is the zero the clearing was done with.
unsigned NFS_THISCALL ClearRecord(void* self) {
    At<unsigned>(self, 0x00) = 0xffffffffu;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned char>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x18) = 0;
    return 0;
}

// 2 копий, по 33 байт.
unsigned* NFS_THISCALL StoreTwoAndPair(unsigned* self, unsigned first,
                                       unsigned second,
                                       const unsigned* pair) {
    self[0] = first;
    self[1] = second;
    self[2] = pair[0];
    self[3] = pair[1];
    return self;
}

// 2 копий, по 33 байт.
unsigned* AddDistance12(unsigned first, unsigned last, unsigned* total) {
    *total += static_cast<unsigned>(static_cast<int>(last - first) / 12);
    return total;
}

// 3 копий, по 22 байт.
// LinkBefore, with the node handed back four bytes short of its start.
void* NFS_THISCALL LinkBeforeBack4(unsigned* self, unsigned* node) {
    unsigned* const head = reinterpret_cast<unsigned*>(*self);
    *self = reinterpret_cast<unsigned>(node);
    head[1] = reinterpret_cast<unsigned>(node);
    node[1] = reinterpret_cast<unsigned>(self);
    node[0] = reinterpret_cast<unsigned>(head);
    return node - 1;
}

// 6 копий, по 11 байт.
bool NFS_THISCALL ThirdWordClear(const unsigned* self) { return self[2] == 0; }

}  // namespace nfs::stl

NFS_BIND_CODE(0x0040d7a0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040d7a0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040d7e0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040d7e0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040d840, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040d840, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040d870, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040d870, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040de00, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040de00, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040de70, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040de70, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0040dea0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0040dea0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00453110, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00453110, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x004b7830, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x004b7830, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x004b78b0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x004b78b0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x004b7a20, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x004b7a20, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x004e4ab0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x004e4ab0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005cd7c0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005cd7c0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005dfc60, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005dfc60, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005dfca0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005dfca0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005e0160, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005e0160, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005e02f0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005e02f0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x005e0400, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x005e0400, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00609220, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00609220, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00609250, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00609250, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00609660, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00609660, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x006eb6b0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x006eb6b0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x006eb750, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x006eb750, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x007030c0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x007030c0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x007030e0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x007030e0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00703180, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00703180, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00703250, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00703250, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x007032b0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x007032b0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x00703470, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x00703470, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0073fc00, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0073fc00, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0073fc40, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0073fc40, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0073fdb0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0073fdb0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0076b1d0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0076b1d0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0076b1f0, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0076b1f0, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0076b370, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0076b370, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0076b910, nfs::stl::AdvanceBy4);
NFS_DIAGNOSTIC_CODE(0x0076b910, nfs::stl::AdvanceBy4);
NFS_BIND_CODE(0x0041bf30, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041bf30, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041bf80, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041bf80, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041bfe0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041bfe0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041c010, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041c010, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041c980, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041c980, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041c9e0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041c9e0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0041ca10, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0041ca10, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00454f30, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00454f30, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x004b78d0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x004b78d0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x004c04c0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x004c04c0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x004c0940, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x004c0940, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x004eaef0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x004eaef0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005cd7e0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005cd7e0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005e6530, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005e6530, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005e6560, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005e6560, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005e6e00, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005e6e00, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005e6f90, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005e6f90, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x005e7010, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x005e7010, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0060c8d0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0060c8d0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0060c900, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0060c900, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0060cc90, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0060cc90, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x006efe30, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x006efe30, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x006efeb0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x006efeb0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00705af0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00705af0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00705b20, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00705b20, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00705bd0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00705bd0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00705c30, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00705c30, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00705f20, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00705f20, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00706060, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00706060, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0074cbd0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0074cbd0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0074cbf0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0074cbf0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0074cd60, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x0074cd60, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00771c70, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00771c70, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00771c90, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00771c90, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00771cb0, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00771cb0, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x00772130, nfs::stl::PlusBy4);
NFS_DIAGNOSTIC_CODE(0x00772130, nfs::stl::PlusBy4);
NFS_BIND_CODE(0x0040c4a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0040c4a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b020, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b020, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b120, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b120, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b160, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b160, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b190, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b190, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b1d0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b1d0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b210, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b210, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041b3f0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041b3f0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041bb40, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041bb40, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041c3b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041c3b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041c540, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041c540, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0041c550, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0041c550, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004247b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004247b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00453500, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00453500, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00453510, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00453510, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004555a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004555a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004555b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004555b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00478b60, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00478b60, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00479000, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00479000, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00488420, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00488420, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0048c1c0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0048c1c0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004b75b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004b75b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004b7640, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004b7640, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004b7db0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004b7db0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004b7dd0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004b7dd0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004c0120, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004c0120, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004c03a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004c03a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004c1310, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004c1310, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004c1340, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004c1340, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004e4930, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004e4930, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x004ea8d0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x004ea8d0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005cd5a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005cd5a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005d1050, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005d1050, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005df470, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005df470, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005dfc40, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005dfc40, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005e5d90, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005e5d90, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x005e6500, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x005e6500, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00608ae0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00608ae0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00608df0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00608df0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0060c4b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0060c4b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0060c580, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0060c580, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x006292f0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x006292f0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00629310, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00629310, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00629450, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00629450, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00634f70, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00634f70, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00634fc0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00634fc0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00635000, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00635000, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00635100, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00635100, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0066d770, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0066d770, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0066da10, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0066da10, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0066da30, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0066da30, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0066f210, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0066f210, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00673fb0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00673fb0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00674ad0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00674ad0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x006765e0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x006765e0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x006954b0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x006954b0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x006a6040, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x006a6040, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x006eb5a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x006eb5a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00703050, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00703050, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00703090, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00703090, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00703120, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00703120, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00705a80, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00705a80, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00705ac0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00705ac0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00705b50, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x00705b50, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0074cea0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0074cea0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0076a220, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0076a220, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x0076a3e0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x0076a3e0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x007710f0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x007710f0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x007711a0, nfs::stl::StepThroughLink);
NFS_DIAGNOSTIC_CODE(0x007711a0, nfs::stl::StepThroughLink);
NFS_BIND_CODE(0x00404de0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00404de0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0041cb00, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0041cb00, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x004251f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x004251f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0042d290, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0042d290, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00504a10, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00504a10, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00504a70, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00504a70, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005067b0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005067b0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005067f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005067f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00508450, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00508450, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00508460, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00508460, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0058b740, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0058b740, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0058b780, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0058b780, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0058b7c0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0058b7c0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00594560, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00594560, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005945b0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005945b0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00594600, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00594600, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0059c560, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0059c560, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0059c5a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0059c5a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0059c5e0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0059c5e0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e7050, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e7050, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e7060, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e7060, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e7070, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e7070, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e7080, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e7080, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e70e0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e70e0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005e70f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005e70f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eaa90, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eaa90, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eaaa0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eaaa0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eaab0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eaab0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eaac0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eaac0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eab00, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eab00, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005eab10, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005eab10, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec860, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec860, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec870, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec870, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec880, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec880, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec890, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec890, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec8a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec8a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x005ec8b0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x005ec8b0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0060ce30, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0060ce30, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0060ce40, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0060ce40, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0060cea0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0060cea0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00610120, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00610120, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00610150, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00610150, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00610190, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00610190, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00612d20, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00612d20, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00612d30, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00612d30, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00612d40, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00612d40, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006355b0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006355b0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0063ff20, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0063ff20, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00643820, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00643820, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065d090, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065d090, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065d0f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065d0f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065d170, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065d170, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065e150, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065e150, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065e1d0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065e1d0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065e250, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065e250, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065eec0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065eec0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065ef00, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065ef00, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0065ef40, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0065ef40, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00675d50, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00675d50, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00675d60, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00675d60, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00675dc0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00675dc0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067ab30, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067ab30, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067ab90, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067ab90, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067abd0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067abd0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067dc00, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067dc00, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067dc10, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067dc10, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0067dc20, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0067dc20, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006a63f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006a63f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006b1110, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006b1110, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006b4f40, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006b4f40, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006d9e80, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006d9e80, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006dd730, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006dd730, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006e1ae0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006e1ae0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006eff40, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006eff40, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006f3cc0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006f3cc0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x006f6750, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x006f6750, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0072b660, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0072b660, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0072d280, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0072d280, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0072e560, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0072e560, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0074cd90, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0074cd90, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x007548a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x007548a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x007589f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x007589f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00772170, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00772170, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x007721d0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x007721d0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00772230, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00772230, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00772290, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00772290, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x007722a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x007722a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x007722d0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x007722d0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a140, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a140, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a1a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a1a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a1e0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a1e0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a220, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a220, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a270, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a270, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077a2a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077a2a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c870, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c870, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c880, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c880, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c890, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c890, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c8a0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c8a0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c8e0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c8e0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0077c8f0, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x0077c8f0, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00792900, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00792900, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00794680, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00794680, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x00794f50, nfs::stl::ReturnSelf);
NFS_DIAGNOSTIC_CODE(0x00794f50, nfs::stl::ReturnSelf);
NFS_BIND_CODE(0x0040be10, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0040be10, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0040d540, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0040d540, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0040d5b0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0040d5b0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0046f760, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0046f760, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0046f9b0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0046f9b0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b7120, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b7120, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b72e0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b72e0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b7310, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b7310, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b75e0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b75e0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b7620, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b7620, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004b7810, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004b7810, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004e4740, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004e4740, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004e4810, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004e4810, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004e4840, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004e4840, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x004e4970, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004e4970, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x00629400, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x00629400, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x00629430, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x00629430, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066da90, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066da90, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dac0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dac0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dae0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dae0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066db10, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066db10, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066db40, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066db40, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066db50, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066db50, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066db80, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066db80, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dbb0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dbb0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dbe0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dbe0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dbf0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dbf0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dc00, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dc00, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dc10, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dc10, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dc40, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dc40, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dc70, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dc70, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dca0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dca0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dcb0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dcb0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066dd00, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066dd00, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066df00, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066df00, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0066e0e0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0066e0e0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x006eb470, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x006eb470, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x006eb4c0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x006eb4c0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x006eb510, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x006eb510, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x00702980, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x00702980, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x00702d90, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x00702d90, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0073fbf0, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0073fbf0, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0076a970, nfs::stl::ClearThreeAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0076a970, nfs::stl::ClearThreeAfterFirst);
NFS_BIND_CODE(0x0040dae0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0040dae0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0040db00, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0040db00, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0040db20, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0040db20, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0040dbb0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0040dbb0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0040dbd0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0040dbd0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x004534a0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x004534a0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x004534c0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x004534c0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0046fad0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0046fad0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x00488450, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x00488450, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x004b79f0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x004b79f0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x004e4b00, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x004e4b00, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x005dfee0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x005dfee0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x005dff50, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x005dff50, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x00609460, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x00609460, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x006094c0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x006094c0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x006298d0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x006298d0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0066e650, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0066e650, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0066eb40, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x0066eb40, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x00695610, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x00695610, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x006eb700, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x006eb700, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x007033a0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x007033a0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x007033c0, nfs::stl::StoreTwoAndDeref);
NFS_DIAGNOSTIC_CODE(0x007033c0, nfs::stl::StoreTwoAndDeref);
NFS_BIND_CODE(0x0040b530, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b530, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b560, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b560, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b590, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b590, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b610, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b610, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b620, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b620, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b930, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b930, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040b990, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040b990, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040eb20, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040eb20, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040f250, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040f250, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040f270, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040f270, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0040f290, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0040f290, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0046ef30, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0046ef30, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0046ef40, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0046ef40, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0046f000, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0046f000, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0046f2a0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0046f2a0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0046fd20, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0046fd20, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b6940, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b6940, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b6a70, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b6a70, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b6b60, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b6b60, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b6c20, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b6c20, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b7d20, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b7d20, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b7da0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b7da0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b80c0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b80c0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b80e0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b80e0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004b8100, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004b8100, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004e4570, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004e4570, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x004e4c10, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x004e4c10, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x005777e0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x005777e0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00577830, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00577830, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x005792d0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x005792d0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00629010, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00629010, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0062a290, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0062a290, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0066cba0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0066cba0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0066cf80, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0066cf80, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0066f1e0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0066f1e0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0066f4a0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0066f4a0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0066f4c0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0066f4c0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695b60, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695b60, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695b80, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695b80, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695ba0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695ba0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695bc0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695bc0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695be0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695be0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00695c00, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00695c00, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x006cc1c0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x006cc1c0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x006eab80, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x006eab80, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x006eac50, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x006eac50, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x006ebd20, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x006ebd20, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x006ec2f0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x006ec2f0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x007400a0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x007400a0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00769790, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00769790, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00769830, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00769830, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x00769850, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x00769850, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x0076c0d0, nfs::stl::SlotAt4);
NFS_DIAGNOSTIC_CODE(0x0076c0d0, nfs::stl::SlotAt4);
NFS_BIND_CODE(0x005944d0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005944d0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x005944e0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005944e0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0059c4c0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0059c4c0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x005ea850, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005ea850, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x005ea860, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005ea860, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x005ec690, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005ec690, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x005ec7f0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x005ec7f0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065de80, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065de80, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065de90, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065de90, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065deb0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065deb0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065dec0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065dec0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ecf0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ecf0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ed00, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ed00, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ed20, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ed20, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ed30, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ed30, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ee70, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ee70, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0065ee80, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x0065ee80, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006d9e20, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006d9e20, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006dd5d0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006dd5d0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006dd5e0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006dd5e0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006dd600, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006dd600, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006dd610, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006dd610, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006e1a40, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006e1a40, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006e1a50, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006e1a50, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006e1a70, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006e1a70, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006e1a80, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006e1a80, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x006e1aa0, nfs::stl::CopySecondWord);
NFS_DIAGNOSTIC_CODE(0x006e1aa0, nfs::stl::CopySecondWord);
NFS_BIND_CODE(0x0041b1a0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0041b1a0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0041b220, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0041b220, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x004247f0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x004247f0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00424b60, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00424b60, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00424bf0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00424bf0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00424c00, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00424c00, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00424c80, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00424c80, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00456760, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00456760, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00456770, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00456770, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0047b920, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0047b920, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0048c570, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0048c570, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x004c64b0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x004c64b0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x004c65e0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x004c65e0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x005ea5a0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x005ea5a0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0060c590, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0060c590, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0060c760, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0060c760, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00634fd0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00634fd0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006351f0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006351f0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x0063fa80, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x0063fa80, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00673fc0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00673fc0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006742d0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006742d0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00674440, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00674440, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00674460, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00674460, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006765f0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006765f0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006797d0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006797d0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006a51b0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006a51b0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006b0ec0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006b0ec0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x006efc10, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x006efc10, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x007087d0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x007087d0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x007087f0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x007087f0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00708810, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x00708810, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x007715e0, nfs::stl::PostStepLink);
NFS_DIAGNOSTIC_CODE(0x007715e0, nfs::stl::PostStepLink);
NFS_BIND_CODE(0x00401f80, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00401f80, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00402150, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00402150, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00404890, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00404890, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00452460, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00452460, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x004530b0, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x004530b0, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x004530e0, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x004530e0, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0046f600, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0046f600, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00486d00, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00486d00, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x004d8850, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x004d8850, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x004d8c50, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x004d8c50, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0050d620, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0050d620, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x005c5c00, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x005c5c00, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x005cbb80, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x005cbb80, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x005e1c30, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x005e1c30, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0064bc50, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0064bc50, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00653770, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00653770, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0066a660, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0066a660, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00694f90, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00694f90, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x006e8cb0, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x006e8cb0, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x006fe3b0, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x006fe3b0, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0073fa10, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0073fa10, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0073fa60, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x0073fa60, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00763550, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00763550, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x00766790, nfs::stl::StoreTwo);
NFS_DIAGNOSTIC_CODE(0x00766790, nfs::stl::StoreTwo);
NFS_BIND_CODE(0x0040fa50, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x0040fa50, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x0041e1a0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x0041e1a0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x0041e670, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x0041e670, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x00425db0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x00425db0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004535f0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004535f0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x00455620, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x00455620, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004b8450, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004b8450, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004b84e0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004b84e0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004c1820, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004c1820, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004c1880, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004c1880, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004c1ab0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004c1ab0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x004c7370, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x004c7370, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x00500950, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x00500950, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x00504b50, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x00504b50, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005cded0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005cded0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005cdf20, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005cdf20, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005cdf50, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005cdf50, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005cdfa0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005cdfa0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005d16d0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005d16d0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005d1710, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005d1710, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005d1730, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005d1730, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x005d1750, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x005d1750, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x0066f700, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x0066f700, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x006769e0, nfs::stl::AdvanceCellBy8);
NFS_DIAGNOSTIC_CODE(0x006769e0, nfs::stl::AdvanceCellBy8);
NFS_BIND_CODE(0x0040c7b0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x0040c7b0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448b20, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448b20, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448b30, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448b30, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448b50, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448b50, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448b60, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448b60, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448b80, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448b80, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00448ba0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00448ba0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00488330, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00488330, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x004ffe00, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x004ffe00, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x004ffec0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x004ffec0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x004ffef0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x004ffef0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519ed0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519ed0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519ef0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519ef0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f00, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f00, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f10, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f10, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f20, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f20, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f30, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f30, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f40, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f40, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f50, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f50, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519f60, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519f60, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00519fa0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00519fa0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00577ff0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00577ff0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x00578000, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x00578000, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x0073faa0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x0073faa0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x0076a4f0, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x0076a4f0, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x007a7c90, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x007a7c90, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x007a7f20, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x007a7f20, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x007a7f30, nfs::stl::UnlinkLinkedBack4);
NFS_DIAGNOSTIC_CODE(0x007a7f30, nfs::stl::UnlinkLinkedBack4);
NFS_BIND_CODE(0x0040ce80, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0040ce80, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0040d5a0, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0040d5a0, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0040f450, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0040f450, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0040f460, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0040f460, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0040f470, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0040f470, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0046fd30, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0046fd30, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0046fd40, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0046fd40, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0046fd50, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0046fd50, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004b7df0, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004b7df0, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004b8120, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004b8120, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004b8130, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004b8130, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004b8140, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004b8140, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004b8150, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004b8150, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004e4a30, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004e4a30, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004e4c20, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x004e4c20, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x005792e0, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x005792e0, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0062a2a0, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0062a2a0, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0066f520, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0066f520, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0066f530, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0066f530, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0066f540, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0066f540, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c10, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c10, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c20, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c20, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c30, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c30, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c40, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c40, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c50, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c50, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x00695c60, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x00695c60, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x006ec310, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x006ec310, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x006ec320, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x006ec320, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x007400b0, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x007400b0, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x0076c100, nfs::stl::DistanceFrom4);
NFS_DIAGNOSTIC_CODE(0x0076c100, nfs::stl::DistanceFrom4);
NFS_BIND_CODE(0x004fa610, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x004fa610, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x004ff860, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x004ff860, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x004ff920, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x004ff920, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x004ffac0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x004ffac0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00577dc0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00577dc0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00654d50, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00654d50, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x0066d010, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x0066d010, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00694b80, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00694b80, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00725840, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00725840, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x007258c0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x007258c0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00725aa0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00725aa0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00725b10, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00725b10, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x00725d20, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x00725d20, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x0073f0a0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x0073f0a0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x007699d0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x007699d0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x0078f2a0, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x0078f2a0, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x0078f360, nfs::stl::LinkBefore);
NFS_DIAGNOSTIC_CODE(0x0078f360, nfs::stl::LinkBefore);
NFS_BIND_CODE(0x0040dc20, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0040dc20, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0040e9f0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0040e9f0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x00452480, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x00452480, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x004524b0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x004524b0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0050d660, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0050d660, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0051a060, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0051a060, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x00579080, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x00579080, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005790a0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005790a0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005790c0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005790c0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005acec0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005acec0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005ad4c0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005ad4c0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005cbba0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005cbba0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005cbbc0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005cbbc0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x005ccd30, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x005ccd30, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x00629a20, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x00629a20, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0066e1e0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0066e1e0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0066eb60, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0066eb60, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0066f1b0, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0066f1b0, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x00695720, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x00695720, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x006eb840, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x006eb840, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x0078f860, nfs::stl::CopyTwoWords);
NFS_DIAGNOSTIC_CODE(0x0078f860, nfs::stl::CopyTwoWords);
NFS_BIND_CODE(0x00401de0, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00401de0, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00402670, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00402670, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00486a60, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00486a60, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00486b90, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00486b90, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00486bb0, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00486bb0, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0050d680, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0050d680, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0051a080, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0051a080, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x005ad4e0, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x005ad4e0, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0068a230, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0068a230, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0068ca30, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0068ca30, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0068e470, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0068e470, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00693370, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x00693370, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x0073fef0, nfs::stl::CopyThreeWords);
NFS_DIAGNOSTIC_CODE(0x0073fef0, nfs::stl::CopyThreeWords);
NFS_BIND_CODE(0x00402970, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00402970, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004484a0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004484a0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004488a0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004488a0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff520, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff520, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff580, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff580, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff600, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff600, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff640, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff640, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff6c0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff6c0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff760, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff760, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff7f0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff7f0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ff830, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ff830, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ffbd0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ffbd0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ffc10, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ffc10, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004ffc90, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x004ffc90, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x006cc010, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x006cc010, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x00725cf0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00725cf0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x00725e10, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00725e10, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x00725e50, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00725e50, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x00725e90, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00725e90, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x0073ebb0, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x0073ebb0, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x0073ec10, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x0073ec10, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x0073f170, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x0073f170, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x00769960, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x00769960, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x0078f200, nfs::stl::UnlinkSelf);
NFS_DIAGNOSTIC_CODE(0x0078f200, nfs::stl::UnlinkSelf);
NFS_BIND_CODE(0x004055d0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x004055d0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x0045c930, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x0045c930, nfs::stl::StoreFour);
NFS_BIND_CODE(0x0045c980, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x0045c980, nfs::stl::StoreFour);
NFS_BIND_CODE(0x004691f0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x004691f0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x0050d5b0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x0050d5b0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x005c77b0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x005c77b0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x006bc870, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x006bc870, nfs::stl::StoreFour);
NFS_BIND_CODE(0x006bc9d0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x006bc9d0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x007325d0, nfs::stl::StoreFour);
NFS_DIAGNOSTIC_CODE(0x007325d0, nfs::stl::StoreFour);
NFS_BIND_CODE(0x00408f90, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x00408f90, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x004ae180, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x004ae180, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x004ae230, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x004ae230, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x004d9870, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x004d9870, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x004d98a0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x004d98a0, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x004e5350, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x004e5350, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x005acea0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x005acea0, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x005d93b0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x005d93b0, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x00667a00, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x00667a00, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x00668f90, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x00668f90, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x0068a500, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x0068a500, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x0068dfb0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x0068dfb0, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x007323a0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x007323a0, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x00763540, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x00763540, nfs::stl::ClearTwo);
NFS_BIND_CODE(0x0040eca0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0040eca0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0040ecf0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0040ecf0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00424990, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00424990, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0042cba0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0042cba0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0042cd90, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0042cd90, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0042cde0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0042cde0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00456fb0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00456fb0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0046f010, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0046f010, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x004b6920, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x004b6920, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x004b6b20, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x004b6b20, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x004c9190, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x004c9190, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x004f43e0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x004f43e0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00519850, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00519850, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x005ec620, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x005ec620, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x005ec6b0, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x005ec6b0, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00612b20, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00612b20, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00612c20, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00612c20, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00708500, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00708500, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0070ae80, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0070ae80, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0070b060, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0070b060, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x0070b370, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x0070b370, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00754500, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00754500, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00758780, nfs::stl::SlotAtIndex4);
NFS_DIAGNOSTIC_CODE(0x00758780, nfs::stl::SlotAtIndex4);
NFS_BIND_CODE(0x00467700, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x00467700, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x0050d5f0, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x0050d5f0, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x005acef0, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x005acef0, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x005ad490, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x005ad490, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x005ad500, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x005ad500, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x005c5830, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x005c5830, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x007623b0, nfs::stl::CopyFourWords);
NFS_DIAGNOSTIC_CODE(0x007623b0, nfs::stl::CopyFourWords);
NFS_BIND_CODE(0x0040bb60, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040bb60, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040bc00, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040bc00, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040bc20, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040bc20, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040bc40, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040bc40, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040ebb0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040ebb0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040f830, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040f830, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040f840, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040f840, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040f860, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040f860, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0040f870, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0040f870, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x004b6a20, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x004b6a20, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x004b6f20, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x004b6f20, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x004b8260, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x004b8260, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x004e46a0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x004e46a0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00579350, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00579350, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005cd4c0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005cd4c0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005de930, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005de930, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005de990, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005de990, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005de9b0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005de9b0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005e1c20, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005e1c20, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005e2150, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005e2150, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x005e2160, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x005e2160, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x006087a0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x006087a0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00609d30, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00609d30, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00609e90, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00609e90, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0062a2f0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0062a2f0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00694d00, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00694d00, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x006eae20, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x006eae20, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x006eae40, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x006eae40, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x006ec2d0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x006ec2d0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x007025c0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x007025c0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00702ae0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00702ae0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00702b30, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00702b30, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00702cc0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00702cc0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00702cf0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00702cf0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00703650, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00703650, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00703cc0, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00703cc0, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00740140, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00740140, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00740160, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00740160, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00769730, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00769730, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00769750, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00769750, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00769870, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x00769870, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0076c250, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0076c250, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x0076c290, nfs::stl::StepBy<4>);
NFS_DIAGNOSTIC_CODE(0x0076c290, nfs::stl::StepBy<4>);
NFS_BIND_CODE(0x00402660, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00402660, nfs::stl::ClearThree);
NFS_BIND_CODE(0x004105d0, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x004105d0, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00466720, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00466720, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00486b80, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00486b80, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00486d40, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00486d40, nfs::stl::ClearThree);
NFS_BIND_CODE(0x0049a490, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x0049a490, nfs::stl::ClearThree);
NFS_BIND_CODE(0x005013d0, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x005013d0, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00511ff0, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00511ff0, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00564970, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00564970, nfs::stl::ClearThree);
NFS_BIND_CODE(0x00567190, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x00567190, nfs::stl::ClearThree);
NFS_BIND_CODE(0x005ad650, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x005ad650, nfs::stl::ClearThree);
NFS_BIND_CODE(0x005ada30, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x005ada30, nfs::stl::ClearThree);
NFS_BIND_CODE(0x005afa80, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x005afa80, nfs::stl::ClearThree);
NFS_BIND_CODE(0x006919a0, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x006919a0, nfs::stl::ClearThree);
NFS_BIND_CODE(0x006bcc70, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x006bcc70, nfs::stl::ClearThree);
NFS_BIND_CODE(0x0073fee0, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x0073fee0, nfs::stl::ClearThree);
NFS_BIND_CODE(0x004022a0, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x004022a0, nfs::stl::StoreThree);
NFS_BIND_CODE(0x0040ab50, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x0040ab50, nfs::stl::StoreThree);
NFS_BIND_CODE(0x00486a20, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x00486a20, nfs::stl::StoreThree);
NFS_BIND_CODE(0x004ae210, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x004ae210, nfs::stl::StoreThree);
NFS_BIND_CODE(0x00564930, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x00564930, nfs::stl::StoreThree);
NFS_BIND_CODE(0x005da950, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x005da950, nfs::stl::StoreThree);
NFS_BIND_CODE(0x006557b0, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x006557b0, nfs::stl::StoreThree);
NFS_BIND_CODE(0x006bc730, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x006bc730, nfs::stl::StoreThree);
NFS_BIND_CODE(0x007031e0, nfs::stl::StoreThree);
NFS_DIAGNOSTIC_CODE(0x007031e0, nfs::stl::StoreThree);
NFS_BIND_CODE(0x0040a5d0, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0040a5d0, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00468040, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x00468040, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00469960, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x00469960, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x004fa720, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x004fa720, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x0050da20, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0050da20, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x005660a0, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x005660a0, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x005ad710, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x005ad710, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x005ad820, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x005ad820, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x0061ff80, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0061ff80, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00668fd0, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x00668fd0, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x0068df00, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0068df00, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x006bcb10, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x006bcb10, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x006bcd10, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x006bcd10, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x006bed70, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x006bed70, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x006bf200, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x006bf200, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x006e8980, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x006e8980, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00737580, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x00737580, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00768e20, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x00768e20, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x0078b8a0, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0078b8a0, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x0078ec10, nfs::stl::StoreFirstWord);
NFS_DIAGNOSTIC_CODE(0x0078ec10, nfs::stl::StoreFirstWord);
NFS_BIND_CODE(0x00401050, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00401050, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00451190, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00451190, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x004511c0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x004511c0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x004525d0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x004525d0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048d6a0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048d6a0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048e1c0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048e1c0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048fc20, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048fc20, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048fc40, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048fc40, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048fc60, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048fc60, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0048fc80, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0048fc80, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00494750, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00494750, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00495030, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00495030, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00495cd0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00495cd0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00496ae0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00496ae0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00497060, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00497060, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00497780, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00497780, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00498d20, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00498d20, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00499870, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00499870, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00499930, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00499930, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049a260, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049a260, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049a300, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049a300, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049a460, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049a460, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049c210, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049c210, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049c8b0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049c8b0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049cab0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049cab0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049cb90, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049cb90, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049cc10, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049cc10, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0049cdf0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x0049cdf0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x005c7570, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x005c7570, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x005c7610, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x005c7610, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x005cd230, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x005cd230, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x005da8e0, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x005da8e0, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x006cb290, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x006cb290, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x0040cf20, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x0040cf20, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x0040ddd0, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x0040ddd0, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x0040fbe0, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x0040fbe0, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x004b7980, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x004b7980, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x004b85f0, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x004b85f0, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x00500440, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x00500440, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x005cd810, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x005cd810, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x005cd840, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x005cd840, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x005cd880, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x005cd880, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x0066e5c0, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x0066e5c0, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x006cc390, nfs::stl::AdvanceBy8);
NFS_DIAGNOSTIC_CODE(0x006cc390, nfs::stl::AdvanceBy8);
NFS_BIND_CODE(0x004bfc00, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x004bfc00, nfs::stl::PostStep4);
NFS_BIND_CODE(0x005cd4d0, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x005cd4d0, nfs::stl::PostStep4);
NFS_BIND_CODE(0x00609df0, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x00609df0, nfs::stl::PostStep4);
NFS_BIND_CODE(0x00703a70, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x00703a70, nfs::stl::PostStep4);
NFS_BIND_CODE(0x00705340, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x00705340, nfs::stl::PostStep4);
NFS_BIND_CODE(0x00705570, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x00705570, nfs::stl::PostStep4);
NFS_BIND_CODE(0x007055c0, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x007055c0, nfs::stl::PostStep4);
NFS_BIND_CODE(0x00705660, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x00705660, nfs::stl::PostStep4);
NFS_BIND_CODE(0x007056a0, nfs::stl::PostStep4);
NFS_DIAGNOSTIC_CODE(0x007056a0, nfs::stl::PostStep4);
NFS_BIND_CODE(0x0041b8b0, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x0041b8b0, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x0041c950, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x0041c950, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x004c08f0, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x004c08f0, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x005046d0, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x005046d0, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x005d1330, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x005d1330, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x005d1360, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x005d1360, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x005d13e0, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x005d13e0, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x00675840, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x00675840, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x006d9a40, nfs::stl::PlusBy8);
NFS_DIAGNOSTIC_CODE(0x006d9a40, nfs::stl::PlusBy8);
NFS_BIND_CODE(0x0040ba00, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x0040ba00, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x004485a0, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x004485a0, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x00448a90, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x00448a90, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x004882c0, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x004882c0, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x004ff550, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x004ff550, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x00577b80, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x00577b80, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x00577d60, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x00577d60, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x0073f460, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x0073f460, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x007a7c70, nfs::stl::UnlinkNodeBack4);
NFS_DIAGNOSTIC_CODE(0x007a7c70, nfs::stl::UnlinkNodeBack4);
NFS_BIND_CODE(0x004691b0, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x004691b0, nfs::stl::ClearFour);
NFS_BIND_CODE(0x004691e0, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x004691e0, nfs::stl::ClearFour);
NFS_BIND_CODE(0x004b49e0, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x004b49e0, nfs::stl::ClearFour);
NFS_BIND_CODE(0x0051ac20, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x0051ac20, nfs::stl::ClearFour);
NFS_BIND_CODE(0x005acee0, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x005acee0, nfs::stl::ClearFour);
NFS_BIND_CODE(0x005ad800, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x005ad800, nfs::stl::ClearFour);
NFS_BIND_CODE(0x007325c0, nfs::stl::ClearFour);
NFS_DIAGNOSTIC_CODE(0x007325c0, nfs::stl::ClearFour);
NFS_BIND_CODE(0x0062a340, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x0062a340, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x0062a390, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x0062a390, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x00637820, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x00637820, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x00637860, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x00637860, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x006ec460, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x006ec460, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x006f0870, nfs::stl::AdvanceCellBy4);
NFS_DIAGNOSTIC_CODE(0x006f0870, nfs::stl::AdvanceCellBy4);
NFS_BIND_CODE(0x00447ab0, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00447ab0, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x004aaad0, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x004aaad0, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x004aaae0, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x004aaae0, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x004af090, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x004af090, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x004afc20, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x004afc20, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00565020, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00565020, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x005ca560, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x005ca560, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00723b60, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00723b60, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0072fb90, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x0072fb90, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00732540, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00732540, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00732560, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00732560, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00732570, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00732570, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00733c00, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00733c00, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00733c10, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00733c10, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00733c20, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00733c20, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x00733c30, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x00733c30, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0073a750, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x0073a750, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0073e570, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x0073e570, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0082a4a0, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x0082a4a0, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0082d050, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x0082d050, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x0040d8e0, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x0040d8e0, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x004b75f0, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x004b75f0, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x004b7cd0, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x004b7cd0, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x004e4a20, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x004e4a20, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x004e4a50, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x004e4a50, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x0066e310, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x0066e310, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x006eb460, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x006eb460, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x006eb4b0, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x006eb4b0, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x006eb500, nfs::stl::DistanceFrom8);
NFS_DIAGNOSTIC_CODE(0x006eb500, nfs::stl::DistanceFrom8);
NFS_BIND_CODE(0x004451e0, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x004451e0, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x00448720, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x00448720, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x004ffc60, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x004ffc60, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x00654db0, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x00654db0, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x00725ae0, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x00725ae0, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x00725b60, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x00725b60, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x00769a10, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x00769a10, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x0078f3b0, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x0078f3b0, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x0078f470, nfs::stl::UnlinkSecondWord);
NFS_DIAGNOSTIC_CODE(0x0078f470, nfs::stl::UnlinkSecondWord);
NFS_BIND_CODE(0x004691c0, nfs::stl::StoreThreeAndZero);
NFS_DIAGNOSTIC_CODE(0x004691c0, nfs::stl::StoreThreeAndZero);
NFS_BIND_CODE(0x00491410, nfs::stl::StoreThreeAndZero);
NFS_DIAGNOSTIC_CODE(0x00491410, nfs::stl::StoreThreeAndZero);
NFS_BIND_CODE(0x006e8c70, nfs::stl::StoreThreeAndZero);
NFS_DIAGNOSTIC_CODE(0x006e8c70, nfs::stl::StoreThreeAndZero);
NFS_BIND_CODE(0x004739c0, nfs::stl::ClearThreeAndTag);
NFS_DIAGNOSTIC_CODE(0x004739c0, nfs::stl::ClearThreeAndTag);
NFS_BIND_CODE(0x004811d0, nfs::stl::ClearThreeAndTag);
NFS_DIAGNOSTIC_CODE(0x004811d0, nfs::stl::ClearThreeAndTag);
NFS_BIND_CODE(0x004813f0, nfs::stl::ClearThreeAndTag);
NFS_DIAGNOSTIC_CODE(0x004813f0, nfs::stl::ClearThreeAndTag);
NFS_BIND_CODE(0x004815f0, nfs::stl::ClearThreeAndTag);
NFS_DIAGNOSTIC_CODE(0x004815f0, nfs::stl::ClearThreeAndTag);
NFS_BIND_CODE(0x004bfe40, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x004bfe40, nfs::stl::PostStep8);
NFS_BIND_CODE(0x004ffde0, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x004ffde0, nfs::stl::PostStep8);
NFS_BIND_CODE(0x005cdc60, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x005cdc60, nfs::stl::PostStep8);
NFS_BIND_CODE(0x005cdd70, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x005cdd70, nfs::stl::PostStep8);
NFS_BIND_CODE(0x005cdda0, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x005cdda0, nfs::stl::PostStep8);
NFS_BIND_CODE(0x007055a0, nfs::stl::PostStep8);
NFS_DIAGNOSTIC_CODE(0x007055a0, nfs::stl::PostStep8);
NFS_BIND_CODE(0x004c68a0, nfs::stl::MinusBy4);
NFS_DIAGNOSTIC_CODE(0x004c68a0, nfs::stl::MinusBy4);
NFS_BIND_CODE(0x005d3350, nfs::stl::MinusBy4);
NFS_DIAGNOSTIC_CODE(0x005d3350, nfs::stl::MinusBy4);
NFS_BIND_CODE(0x00706f30, nfs::stl::MinusBy4);
NFS_DIAGNOSTIC_CODE(0x00706f30, nfs::stl::MinusBy4);
NFS_BIND_CODE(0x00706f70, nfs::stl::MinusBy4);
NFS_DIAGNOSTIC_CODE(0x00706f70, nfs::stl::MinusBy4);
NFS_BIND_CODE(0x006cc2e0, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x006cc2e0, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x0073ed00, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x0073ed00, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x0073f890, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x0073f890, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x0073fa50, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x0073fa50, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x0076a890, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x0076a890, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x0076a8a0, nfs::stl::UnlinkLinkedBack16);
NFS_DIAGNOSTIC_CODE(0x0076a8a0, nfs::stl::UnlinkLinkedBack16);
NFS_BIND_CODE(0x00447620, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x00447620, nfs::stl::ClearFive);
NFS_BIND_CODE(0x0048e0a0, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x0048e0a0, nfs::stl::ClearFive);
NFS_BIND_CODE(0x004abf90, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x004abf90, nfs::stl::ClearFive);
NFS_BIND_CODE(0x004b0650, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x004b0650, nfs::stl::ClearFive);
NFS_BIND_CODE(0x0050e0d0, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x0050e0d0, nfs::stl::ClearFive);
NFS_BIND_CODE(0x007a19e0, nfs::stl::ClearFive);
NFS_DIAGNOSTIC_CODE(0x007a19e0, nfs::stl::ClearFive);
NFS_BIND_CODE(0x0048d750, nfs::stl::CopyFourWordsOut);
NFS_DIAGNOSTIC_CODE(0x0048d750, nfs::stl::CopyFourWordsOut);
NFS_BIND_CODE(0x005c5af0, nfs::stl::CopyFourWordsOut);
NFS_DIAGNOSTIC_CODE(0x005c5af0, nfs::stl::CopyFourWordsOut);
NFS_BIND_CODE(0x005c5b60, nfs::stl::CopyFourWordsOut);
NFS_DIAGNOSTIC_CODE(0x005c5b60, nfs::stl::CopyFourWordsOut);
NFS_BIND_CODE(0x00409570, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00409570, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x0041fa40, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x0041fa40, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00421940, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00421940, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00421aa0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00421aa0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00431eb0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00431eb0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x004627e0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x004627e0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x0048d3f0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x0048d3f0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00512310, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00512310, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00516380, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00516380, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00652ff0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00652ff0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00653010, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00653010, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00653020, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00653020, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00653030, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00653030, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x0067bba0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x0067bba0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x006936c0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x006936c0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x006b3c70, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x006b3c70, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x006be440, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x006be440, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x007237b0, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x007237b0, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00732550, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00732550, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00733690, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00733690, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x00733c80, nfs::stl::ReturnFalse);
NFS_DIAGNOSTIC_CODE(0x00733c80, nfs::stl::ReturnFalse);
NFS_BIND_CODE(0x004c91a0, nfs::stl::ClearFourAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004c91a0, nfs::stl::ClearFourAfterFirst);
NFS_BIND_CODE(0x004ca5d0, nfs::stl::ClearFourAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004ca5d0, nfs::stl::ClearFourAfterFirst);
NFS_BIND_CODE(0x004cc500, nfs::stl::ClearFourAfterFirst);
NFS_DIAGNOSTIC_CODE(0x004cc500, nfs::stl::ClearFourAfterFirst);
NFS_BIND_CODE(0x0070b210, nfs::stl::ClearFourAfterFirst);
NFS_DIAGNOSTIC_CODE(0x0070b210, nfs::stl::ClearFourAfterFirst);
NFS_BIND_CODE(0x007851a0, nfs::stl::ClearFourAfterFirst);
NFS_DIAGNOSTIC_CODE(0x007851a0, nfs::stl::ClearFourAfterFirst);
NFS_BIND_CODE(0x00494a20, nfs::stl::MaskFromWidth);
NFS_DIAGNOSTIC_CODE(0x00494a20, nfs::stl::MaskFromWidth);
NFS_BIND_CODE(0x00494e90, nfs::stl::MaskFromWidth);
NFS_DIAGNOSTIC_CODE(0x00494e90, nfs::stl::MaskFromWidth);
NFS_BIND_CODE(0x00495ac0, nfs::stl::MaskFromWidth);
NFS_DIAGNOSTIC_CODE(0x00495ac0, nfs::stl::MaskFromWidth);
NFS_BIND_CODE(0x00496f10, nfs::stl::MaskFromWidth);
NFS_DIAGNOSTIC_CODE(0x00496f10, nfs::stl::MaskFromWidth);
NFS_BIND_CODE(0x0040bcf0, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x0040bcf0, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x004b68b0, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x004b68b0, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x004b6ae0, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x004b6ae0, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x004e4610, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x004e4610, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x004e4660, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x004e4660, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x0066dcf0, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x0066dcf0, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x006eaee0, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x006eaee0, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x006eaf30, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x006eaf30, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x006eaf90, nfs::stl::SlotAt8);
NFS_DIAGNOSTIC_CODE(0x006eaf90, nfs::stl::SlotAt8);
NFS_BIND_CODE(0x004c0620, nfs::stl::RetreatBy4);
NFS_DIAGNOSTIC_CODE(0x004c0620, nfs::stl::RetreatBy4);
NFS_BIND_CODE(0x005d12e0, nfs::stl::RetreatBy4);
NFS_DIAGNOSTIC_CODE(0x005d12e0, nfs::stl::RetreatBy4);
NFS_BIND_CODE(0x00703d30, nfs::stl::RetreatBy4);
NFS_DIAGNOSTIC_CODE(0x00703d30, nfs::stl::RetreatBy4);
NFS_BIND_CODE(0x00703d70, nfs::stl::RetreatBy4);
NFS_DIAGNOSTIC_CODE(0x00703d70, nfs::stl::RetreatBy4);
NFS_BIND_CODE(0x0073edb0, nfs::stl::UnlinkNodeBack16);
NFS_DIAGNOSTIC_CODE(0x0073edb0, nfs::stl::UnlinkNodeBack16);
NFS_BIND_CODE(0x0073f1a0, nfs::stl::UnlinkNodeBack16);
NFS_DIAGNOSTIC_CODE(0x0073f1a0, nfs::stl::UnlinkNodeBack16);
NFS_BIND_CODE(0x00769b20, nfs::stl::UnlinkNodeBack16);
NFS_DIAGNOSTIC_CODE(0x00769b20, nfs::stl::UnlinkNodeBack16);
NFS_BIND_CODE(0x00769bb0, nfs::stl::UnlinkNodeBack16);
NFS_DIAGNOSTIC_CODE(0x00769bb0, nfs::stl::UnlinkNodeBack16);
NFS_BIND_CODE(0x00655ad0, nfs::stl::TakeThreeAndReset);
NFS_DIAGNOSTIC_CODE(0x00655ad0, nfs::stl::TakeThreeAndReset);
NFS_BIND_CODE(0x00703320, nfs::stl::TakeThreeAndReset);
NFS_DIAGNOSTIC_CODE(0x00703320, nfs::stl::TakeThreeAndReset);
NFS_BIND_CODE(0x00453590, nfs::stl::AdvanceCellBy16);
NFS_DIAGNOSTIC_CODE(0x00453590, nfs::stl::AdvanceCellBy16);
NFS_BIND_CODE(0x004555e0, nfs::stl::AdvanceCellBy16);
NFS_DIAGNOSTIC_CODE(0x004555e0, nfs::stl::AdvanceCellBy16);
NFS_BIND_CODE(0x006ec430, nfs::stl::AdvanceCellBy16);
NFS_DIAGNOSTIC_CODE(0x006ec430, nfs::stl::AdvanceCellBy16);
NFS_BIND_CODE(0x006f0850, nfs::stl::AdvanceCellBy16);
NFS_DIAGNOSTIC_CODE(0x006f0850, nfs::stl::AdvanceCellBy16);
NFS_BIND_CODE(0x004b32a0, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004b32a0, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004b5600, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004b5600, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004b6280, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004b6280, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004c4660, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004c4660, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004f6420, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004f6420, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004f65a0, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004f65a0, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004f6680, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004f6680, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004f7200, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x004f7200, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x0082b870, nfs::stl::CARSFX_Siren_GetController);
NFS_DIAGNOSTIC_CODE(0x0082b870, nfs::stl::CARSFX_Siren_GetController);
NFS_BIND_CODE(0x004c1a40, nfs::stl::MinusBy8);
NFS_DIAGNOSTIC_CODE(0x004c1a40, nfs::stl::MinusBy8);
NFS_BIND_CODE(0x005d1870, nfs::stl::MinusBy8);
NFS_DIAGNOSTIC_CODE(0x005d1870, nfs::stl::MinusBy8);
NFS_BIND_CODE(0x005d1890, nfs::stl::MinusBy8);
NFS_DIAGNOSTIC_CODE(0x005d1890, nfs::stl::MinusBy8);
NFS_BIND_CODE(0x0058b600, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x0058b600, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x005e68f0, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x005e68f0, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x0065d1a0, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x0065d1a0, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x0065d1b0, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x0065d1b0, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x006d9d60, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x006d9d60, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x006d9e30, nfs::stl::StoreSecondWord);
NFS_DIAGNOSTIC_CODE(0x006d9e30, nfs::stl::StoreSecondWord);
NFS_BIND_CODE(0x004054b0, nfs::stl::StoreFirstAndOne);
NFS_DIAGNOSTIC_CODE(0x004054b0, nfs::stl::StoreFirstAndOne);
NFS_BIND_CODE(0x0066dd10, nfs::stl::StoreFirstAndOne);
NFS_DIAGNOSTIC_CODE(0x0066dd10, nfs::stl::StoreFirstAndOne);
NFS_BIND_CODE(0x006eb480, nfs::stl::StoreFirstAndOne);
NFS_DIAGNOSTIC_CODE(0x006eb480, nfs::stl::StoreFirstAndOne);
NFS_BIND_CODE(0x006eb4d0, nfs::stl::StoreFirstAndOne);
NFS_DIAGNOSTIC_CODE(0x006eb4d0, nfs::stl::StoreFirstAndOne);
NFS_BIND_CODE(0x006eb520, nfs::stl::StoreFirstAndOne);
NFS_DIAGNOSTIC_CODE(0x006eb520, nfs::stl::StoreFirstAndOne);
NFS_BIND_CODE(0x004d8cd0, nfs::stl::ClearTwoNoAnswer);
NFS_DIAGNOSTIC_CODE(0x004d8cd0, nfs::stl::ClearTwoNoAnswer);
NFS_BIND_CODE(0x00668fa0, nfs::stl::ClearTwoNoAnswer);
NFS_DIAGNOSTIC_CODE(0x00668fa0, nfs::stl::ClearTwoNoAnswer);
NFS_BIND_CODE(0x0068dfc0, nfs::stl::ClearTwoNoAnswer);
NFS_DIAGNOSTIC_CODE(0x0068dfc0, nfs::stl::ClearTwoNoAnswer);
NFS_BIND_CODE(0x00691a00, nfs::stl::ClearTwoNoAnswer);
NFS_DIAGNOSTIC_CODE(0x00691a00, nfs::stl::ClearTwoNoAnswer);
NFS_BIND_CODE(0x00450ed0, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x00450ed0, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x00452630, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x00452630, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x004ae140, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x004ae140, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x005de1f0, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x005de1f0, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x005de8e0, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x005de8e0, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x005de900, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x005de900, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x005de940, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x005de940, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x005de970, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x005de970, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x0078b350, nfs::stl::FirstWordSet);
NFS_DIAGNOSTIC_CODE(0x0078b350, nfs::stl::FirstWordSet);
NFS_BIND_CODE(0x00448760, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x00448760, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x00448800, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x00448800, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x00448840, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x00448840, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x004ff590, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x004ff590, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x004ff740, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x004ff740, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x0073f4b0, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x0073f4b0, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x007699a0, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x007699a0, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x007a7be0, nfs::stl::UnlinkSelfBack4);
NFS_DIAGNOSTIC_CODE(0x007a7be0, nfs::stl::UnlinkSelfBack4);
NFS_BIND_CODE(0x007729a0, nfs::stl::AddDistance20);
NFS_DIAGNOSTIC_CODE(0x007729a0, nfs::stl::AddDistance20);
NFS_BIND_CODE(0x0077a620, nfs::stl::AddDistance20);
NFS_DIAGNOSTIC_CODE(0x0077a620, nfs::stl::AddDistance20);
NFS_BIND_CODE(0x00477c70, nfs::stl::StoreThreeWideFrom);
NFS_DIAGNOSTIC_CODE(0x00477c70, nfs::stl::StoreThreeWideFrom);
NFS_BIND_CODE(0x0065bdb0, nfs::stl::StoreThreeWideFrom);
NFS_DIAGNOSTIC_CODE(0x0065bdb0, nfs::stl::StoreThreeWideFrom);
NFS_BIND_CODE(0x00477ca0, nfs::stl::StoreThreeWide);
NFS_DIAGNOSTIC_CODE(0x00477ca0, nfs::stl::StoreThreeWide);
NFS_BIND_CODE(0x0065bde0, nfs::stl::StoreThreeWide);
NFS_DIAGNOSTIC_CODE(0x0065bde0, nfs::stl::StoreThreeWide);
NFS_BIND_CODE(0x004ac1d0, nfs::stl::ClearRecord);
NFS_DIAGNOSTIC_CODE(0x004ac1d0, nfs::stl::ClearRecord);
NFS_BIND_CODE(0x004b8b40, nfs::stl::ClearRecord);
NFS_DIAGNOSTIC_CODE(0x004b8b40, nfs::stl::ClearRecord);
NFS_BIND_CODE(0x004b79c0, nfs::stl::StoreTwoAndPair);
NFS_DIAGNOSTIC_CODE(0x004b79c0, nfs::stl::StoreTwoAndPair);
NFS_BIND_CODE(0x0076b230, nfs::stl::StoreTwoAndPair);
NFS_DIAGNOSTIC_CODE(0x0076b230, nfs::stl::StoreTwoAndPair);
NFS_BIND_CODE(0x004b8510, nfs::stl::AddDistance12);
NFS_DIAGNOSTIC_CODE(0x004b8510, nfs::stl::AddDistance12);
NFS_BIND_CODE(0x004c18a0, nfs::stl::AddDistance12);
NFS_DIAGNOSTIC_CODE(0x004c18a0, nfs::stl::AddDistance12);
NFS_BIND_CODE(0x004ff530, nfs::stl::LinkBeforeBack4);
NFS_DIAGNOSTIC_CODE(0x004ff530, nfs::stl::LinkBeforeBack4);
NFS_BIND_CODE(0x00577b40, nfs::stl::LinkBeforeBack4);
NFS_DIAGNOSTIC_CODE(0x00577b40, nfs::stl::LinkBeforeBack4);
NFS_BIND_CODE(0x0073f420, nfs::stl::LinkBeforeBack4);
NFS_DIAGNOSTIC_CODE(0x0073f420, nfs::stl::LinkBeforeBack4);
NFS_BIND_CODE(0x0040b840, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x0040b840, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x0040b850, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x0040b850, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x005e5c50, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x005e5c50, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x00608740, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x00608740, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x00608800, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x00608800, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x006eab50, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x006eab50, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x00702350, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x00702350, nfs::stl::ThirdWordClear);
NFS_BIND_CODE(0x00702370, nfs::stl::ThirdWordClear);
NFS_DIAGNOSTIC_CODE(0x00702370, nfs::stl::ThirdWordClear);

NFS_BIND_CODE(0x0040bcd0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040bcd0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040ce00, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040ce00, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040ce90, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040ce90, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040cf00, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040cf00, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040cf40, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040cf40, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040cfd0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040cfd0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d070, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d070, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d0b0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d0b0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d160, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d160, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d220, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d220, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d2e0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d2e0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d350, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d350, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d400, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d400, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d4a0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d4a0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d500, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d500, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d560, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d560, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d600, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d600, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d680, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d680, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d6a0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d6a0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d6c0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d6c0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d6e0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d6e0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d740, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d740, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d760, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d760, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040d780, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040d780, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040df70, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040df70, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e730, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e730, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e740, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e740, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e780, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e780, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e790, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e790, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e7a0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e7a0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e7b0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e7b0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e7c0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e7c0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e7d0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e7d0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e810, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e810, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e840, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e840, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e850, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e850, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e860, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e860, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e8b0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e8b0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e8c0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e8c0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e8d0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e8d0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e8e0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e8e0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e8f0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e8f0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040e9e0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0040e9e0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041b6b0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041b6b0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041b8a0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041b8a0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041b960, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041b960, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041b970, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041b970, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041b980, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041b980, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bb60, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bb60, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bc20, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bc20, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bdb0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bdb0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041be20, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041be20, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041be40, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041be40, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041be60, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041be60, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041be80, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041be80, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bee0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bee0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bf00, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bf00, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041bf20, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041bf20, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c7c0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c7c0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c7e0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c7e0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c800, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c800, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c810, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c810, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c830, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c830, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c850, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c850, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c870, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c870, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0041c890, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0041c890, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424f80, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424f80, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424f90, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424f90, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424fa0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424fa0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424fb0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424fb0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424fd0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424fd0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424fe0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424fe0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00424ff0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00424ff0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x00425000, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x00425000, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042cf30, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042cf30, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042cf40, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042cf40, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042cfa0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042cfa0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042cfb0, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042cfb0, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042d050, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042d050, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042d060, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042d060, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042d070, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042d070, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0042d080, nfs::stl::ReturnSelfOneArg);
NFS_DIAGNOSTIC_CODE(0x0042d080, nfs::stl::ReturnSelfOneArg);
NFS_BIND_CODE(0x0040b960, nfs::stl::StepBy<32>);
NFS_DIAGNOSTIC_CODE(0x0040b960, nfs::stl::StepBy<32>);
NFS_BIND_CODE(0x0040ba70, nfs::stl::StepBy<32>);
NFS_DIAGNOSTIC_CODE(0x0040ba70, nfs::stl::StepBy<32>);
NFS_BIND_CODE(0x0040ba90, nfs::stl::StepBy<32>);
NFS_DIAGNOSTIC_CODE(0x0040ba90, nfs::stl::StepBy<32>);
NFS_BIND_CODE(0x0040baa0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x0040baa0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x0040bab0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x0040bab0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x0040bbb0, nfs::stl::StepBy<12>);
NFS_DIAGNOSTIC_CODE(0x0040bbb0, nfs::stl::StepBy<12>);
NFS_BIND_CODE(0x0040f2d0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x0040f2d0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x0040f2e0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x0040f2e0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x0040f740, nfs::stl::StepBy<-32>);
NFS_DIAGNOSTIC_CODE(0x0040f740, nfs::stl::StepBy<-32>);
NFS_BIND_CODE(0x0040f7c0, nfs::stl::StepBy<12>);
NFS_DIAGNOSTIC_CODE(0x0040f7c0, nfs::stl::StepBy<12>);
NFS_BIND_CODE(0x0040f850, nfs::stl::StepBy<28>);
NFS_DIAGNOSTIC_CODE(0x0040f850, nfs::stl::StepBy<28>);
NFS_BIND_CODE(0x0040f880, nfs::stl::StepBy<12>);
NFS_DIAGNOSTIC_CODE(0x0040f880, nfs::stl::StepBy<12>);
NFS_BIND_CODE(0x004b71e0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x004b71e0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x004b7210, nfs::stl::StepBy<44>);
NFS_DIAGNOSTIC_CODE(0x004b7210, nfs::stl::StepBy<44>);
NFS_BIND_CODE(0x004b8110, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x004b8110, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x004b82a0, nfs::stl::StepBy<-8>);
NFS_DIAGNOSTIC_CODE(0x004b82a0, nfs::stl::StepBy<-8>);
NFS_BIND_CODE(0x004ffdd0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x004ffdd0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x005cdaa0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x005cdaa0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x005cdab0, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x005cdab0, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x005cdc70, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x005cdc70, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x005cdc80, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x005cdc80, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x005cdd80, nfs::stl::StepBy<-8>);
NFS_DIAGNOSTIC_CODE(0x005cdd80, nfs::stl::StepBy<-8>);
NFS_BIND_CODE(0x005cddb0, nfs::stl::StepBy<-8>);
NFS_DIAGNOSTIC_CODE(0x005cddb0, nfs::stl::StepBy<-8>);
NFS_BIND_CODE(0x005cde00, nfs::stl::StepBy<-4>);
NFS_DIAGNOSTIC_CODE(0x005cde00, nfs::stl::StepBy<-4>);
NFS_BIND_CODE(0x00654fa0, nfs::stl::StepBy<36>);
NFS_DIAGNOSTIC_CODE(0x00654fa0, nfs::stl::StepBy<36>);
NFS_BIND_CODE(0x0066f510, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x0066f510, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x006cc190, nfs::stl::StepBy<8>);
NFS_DIAGNOSTIC_CODE(0x006cc190, nfs::stl::StepBy<8>);
NFS_BIND_CODE(0x006cc470, nfs::stl::StepBy<24>);
NFS_DIAGNOSTIC_CODE(0x006cc470, nfs::stl::StepBy<24>);
NFS_BIND_CODE(0x006cc4a0, nfs::stl::StepBy<12>);
NFS_DIAGNOSTIC_CODE(0x006cc4a0, nfs::stl::StepBy<12>);
NFS_BIND_CODE(0x006eade0, nfs::stl::StepBy<16>);
NFS_DIAGNOSTIC_CODE(0x006eade0, nfs::stl::StepBy<16>);
NFS_BIND_CODE(0x006ebd30, nfs::stl::StepBy<16>);
NFS_DIAGNOSTIC_CODE(0x006ebd30, nfs::stl::StepBy<16>);
NFS_BIND_CODE(0x00703c00, nfs::stl::StepBy<-4>);
NFS_DIAGNOSTIC_CODE(0x00703c00, nfs::stl::StepBy<-4>);
NFS_BIND_CODE(0x00703c20, nfs::stl::StepBy<-44>);
NFS_DIAGNOSTIC_CODE(0x00703c20, nfs::stl::StepBy<-44>);
NFS_BIND_CODE(0x00703c40, nfs::stl::StepBy<-4>);
NFS_DIAGNOSTIC_CODE(0x00703c40, nfs::stl::StepBy<-4>);
NFS_BIND_CODE(0x007697d0, nfs::stl::StepBy<48>);
NFS_DIAGNOSTIC_CODE(0x007697d0, nfs::stl::StepBy<48>);
NFS_BIND_CODE(0x007697f0, nfs::stl::StepBy<40>);
NFS_DIAGNOSTIC_CODE(0x007697f0, nfs::stl::StepBy<40>);
NFS_BIND_CODE(0x0076c0f0, nfs::stl::StepBy<40>);
NFS_DIAGNOSTIC_CODE(0x0076c0f0, nfs::stl::StepBy<40>);
NFS_BIND_CODE(0x0076c270, nfs::stl::StepBy<48>);
NFS_DIAGNOSTIC_CODE(0x0076c270, nfs::stl::StepBy<48>);

// Копии, найденные `make twins` 7 сентября 2026: те же байты по другому
// адресу, каждая проверена на то, что ни один относительный переход не
// уходит за пределы своего тела.
NFS_BIND_CODE(0x00830ed1, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00830ed1, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x00830ed6, nfs::stl::ReturnSecondArgument);
NFS_DIAGNOSTIC_CODE(0x00830ed6, nfs::stl::ReturnSecondArgument);
NFS_BIND_CODE(0x005ad5e0, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x005ad5e0, nfs::stl::ClearTwo);
