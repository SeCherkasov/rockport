#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/class_008b7fa0.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/frontend/career/infraction_counters.h"
#include "game/frontend/legacy/class_008a071c.h"
#include "game/frontend/online/lobby_endpoint_defaults.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Leaves out of the 0x0056D000..0x0056FE00 stretch: field initialisers,
// counter arithmetic, small table scans and a handful of bounded buffer
// copies. Every original here calls nothing at all -- not one `call` leaves
// any of these bodies -- so the file needs no declarations of the game's own
// functions and no OriginalAt. What ties them together is only that: they are
// the leaves of that stretch, taken in one pass.
//
// Two habits are worth naming before the bodies.
//
// The `rep movs` and `rep stos` of the originals are written here as the same
// instructions rather than as loops. A copy loop at -O3 turns into a call to
// memcpy or memset, and there is no C runtime standing beside the game; the
// instruction is also what the original actually runs, byte for byte.
//
// Where the original ends with `mov eax,ecx` -- MSVC's way of handing `this`
// back out of a constructor -- the replacement returns `void*`. Where eax is
// merely left holding the zero the body used as a store source, the
// replacement is `void`: the original clobbers eax there too, so nothing can
// have been carrying a value through the call.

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

// `rep movsd` followed by the `rep movsb` tail, the pair the originals run.
// The two statements share the updated edi/esi, which is why the tail lands
// where the dwords stopped.
inline void MoveBytes(void* dst, const void* src, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3;
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(dst), "+S"(src), "+c"(tail)
                     :
                     : "memory");
}

inline void MoveDwords(void* dst, const void* src, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(count)
                     :
                     : "memory");
}

// `rep stosd`. The answer is where edi stopped, because one caller writes a
// trailing word at that very place.
inline void* FillDwords(void* dst, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(count)
                     : "a"(value)
                     : "memory");
    return dst;
}

}  // namespace

// The four words at +0x08 are the initial state of MD5; +0x04 is the bit
// count and +0x58 a flag. Named for the address, not for the algorithm: only
// the constants say what this is, and the rest of the object is not read here.
void NFS_THISCALL Init_56d370(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0x67452301;
    At<unsigned>(self, 0xc) = 0xefcdab89;
    At<unsigned>(self, 0x10) = 0x98badcfe;
    At<unsigned>(self, 0x14) = 0x10325476;
    At<unsigned char>(self, 0x58) = 0;
}

// Append into a buffer that must not run past `limit`: the copy happens only
// if the destination end fits. The answer differs between the two paths -- the
// end of what was written when it fitted, the unchanged start when it did not
// -- so a caller can tell one from the other by comparing against what it
// passed in.
void* WriteIfItFits_56d3a0(void* dst, const void* src, unsigned count,
                           const void* limit) {
    const unsigned end = reinterpret_cast<unsigned>(dst) + count;
    if (end > reinterpret_cast<unsigned>(limit)) {
        return dst;
    }
    MoveBytes(dst, src, count);
    return reinterpret_cast<void*>(end);
}

// The mirror of the above, reading instead of writing: the bound is checked
// against the source end, and the answer is that end on both paths -- the
// cursor moves whether or not anything was copied.
void* ReadIfItFits_56d3d0(void* dst, const void* src, unsigned count,
                          const void* limit) {
    const unsigned end = reinterpret_cast<unsigned>(src) + count;
    if (end <= reinterpret_cast<unsigned>(limit)) {
        MoveBytes(dst, src, count);
    }
    return reinterpret_cast<void*>(end);
}

void* NFS_THISCALL Construct_56d400(void* self) {
    At<unsigned>(self, 0x0) = 0xae83b9db;
    At<unsigned>(self, 0x4) = 0x6a97b51f;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0x40;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned char>(self, 0x14) = 0;
    return self;
}


// 0x3F800000 is 1.0f written as a dword, which is how the original writes it.
void NFS_THISCALL Init_56d5a0(void* self) {
    At<unsigned>(self, 0x0) = 0x3f800000;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned char>(self, 0xc) = 0;
}


// Subtract, stopping at zero rather than wrapping. The comparison is
// unsigned, so a large argument empties the field instead of making it huge.
void NFS_THISCALL SubtractClamped_56d7a0(void* self, unsigned amount) {
    const unsigned left = At<unsigned>(self, 0xc);
    if (amount > left) {
        At<unsigned>(self, 0xc) = 0;
    } else {
        At<unsigned>(self, 0xc) = left - amount;
    }
}

void NFS_THISCALL SetFlag_56d7c0(void* self, unsigned char extend) {
    At<unsigned>(self, 0x4) |= 2;
    if (extend != 0) {
        At<unsigned>(self, 0xc) += 0x2710;
    }
}

unsigned NFS_STDCALL Pick_56d7f0(unsigned char which) {
    return which != 0 ? 0x735u : 0x59f9u;
}

// The run from +0x20 to +0x74 is written out rather than looped: a loop of
// adjacent zero stores turns into a call to memset at -O3, and there is no
// memset here to call.
void* NFS_THISCALL Clear_56db40(void* self) {
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x48) = 0;
    At<unsigned>(self, 0x4c) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x58) = 0;
    At<unsigned>(self, 0x5c) = 0;
    At<unsigned>(self, 0x60) = 0;
    At<unsigned>(self, 0x64) = 0;
    At<unsigned>(self, 0x68) = 0;
    At<unsigned>(self, 0x6c) = 0;
    At<unsigned>(self, 0x70) = 0;
    At<unsigned>(self, 0x74) = 0;
    At<unsigned>(self, 0xa8) = 0;
    At<unsigned>(self, 0xac) = 0;
    return self;
}

// Three constants over two unsigned thresholds. The original reaches the
// middle one through `sbb eax,eax; and; add`, which is the mask form of
// `key < 9 ? 0x895EC0AE : 0x9129E7FB` -- 0xF834D8B3 + 0x9129E7FB is
// 0x895EC0AE with the carry dropped.
unsigned NFS_THISCALL Pick_56de70(void* /*self*/, unsigned key) {
    if (key < 5) {
        return 0x8a21b882;
    }
    return key < 9 ? 0x895ec0aeu : 0x9129e7fbu;
}

bool NFS_THISCALL Matches_56dff0(void* /*self*/, unsigned key) {
    return key == 0x033fa23a || key == 0x5392e4fd;
}

void* NFS_THISCALL Clear_56e160(void* self) {
    At<unsigned char>(self, 0x0) = 0;
    At<unsigned char>(self, 0x1) = 0;
    At<unsigned char>(self, 0x2) = 0;
    At<unsigned char>(self, 0x3) = 0;
    At<unsigned char>(self, 0x4) = 0;
    At<unsigned char>(self, 0x5) = 0;
    return self;
}


// Bit 6 of the dword at +0x12C of the object behind 0x0091CF90 chooses
// between the mutable loopback text and the mutable EA host text prefix.
const char* Host_56e440() {
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    if (((flags >> 6) & 1) != 0) {
        return reinterpret_cast<const char*>(NFS_AT_INT(
            data_008F42EC, __builtin_offsetof(::nfs::copy::Data_008F42EC, text)));
    }
    return DefaultLobbyHost();
}

// The port that goes with the host above, off the same bit.
unsigned short Port_56e460() {
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    if (((flags >> 6) & 1) != 0) {
        return Global<const unsigned short>(NFS_AT(data_008F430C));
    }
    return DefaultLobbyPort();
}

void NFS_THISCALL OnlineCreateUserSettings_Initialize(void* self) {
    At<unsigned char>(self, 0x0) = 0;
    At<unsigned char>(self, 0x11) = 0;
    At<unsigned char>(self, 0x33) = 0;
    At<unsigned char>(self, 0x22) = 0;
    At<unsigned char>(self, 0x66) = 0;
    At<unsigned char>(self, 0xcc) = 1;
    At<unsigned char>(self, 0xcd) = 1;
    At<unsigned char>(self, 0xdc) = 0;
    At<unsigned>(self, 0xd0) = 1;
    At<unsigned>(self, 0xd4) = 1;
    At<unsigned>(self, 0xd8) = 0x7d3;
    At<unsigned>(self, 0xe0) = 0;
}

// Dots to underscores over a counted range. The count is signed and a
// non-positive one leaves the text alone.
void FixDot(char* text, int length) {
    for (int i = 0; i < length; ++i) {
        if (text[i] == 0x2e) {
            text[i] = 0x5f;
        }
    }
}

void NFS_THISCALL Init_56e5b0(void* self) {
    // `self` is the part at +0x44 of the Class_008B7FA0; the caller hands
    // it on as `this+0x44` (call @007bf2c6).
    auto* const object = reinterpret_cast<::nfs::frontend::Class_008B7FA0*>(
        static_cast<unsigned char*>(self) - 0x44);
    object->field_4c = 1;
    object->field_4d = 1;
    object->field_4e = 1;
    object->field_4f = 1;
    object->field_4b = 3;
    object->field_50 = 0;
    object->field_49 = 0;
    object->field_48 = 2;
    object->field_4a = 0;
    object->field_54 = 0;
    object->field_58 = 0;
    object->field_51 = 3;
}

void NFS_THISCALL Init_56e5e0(void* self) {
    At<unsigned char>(self, 0x5) = 0;
    At<unsigned char>(self, 0x4) = 3;
    At<unsigned char>(self, 0x6) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned char>(self, 0xc) = 0;
}

// A total, a per-slot tally at eight bytes a slot, and a second total behind
// a flag. -1 means no slot.
void NFS_THISCALL Count_56e600(void* self, int slot, unsigned char flag) {
    ++At<unsigned>(self, 0xa04);
    if (slot != -1) {
        ++At<unsigned>(self, 0xa10 + static_cast<unsigned>(slot) * 8);
    }
    if (flag != 0) {
        ++At<unsigned>(self, 0xa20);
    }
}

// Linear scan of 0x140 eight-byte records for one whose word at +0x00 and
// bytes at +0x03 and +0x02 match the three arguments. All three fields are
// sign-extended before the comparison, which matters for the two bytes.
//
// ecx has to come back untouched. The original walks the table in eax
// (`lea eax,[ecx+0x2]` and `add eax,0x8`) and never writes ecx, so its caller
// at 0x0056E6E0 -- which does not load ecx at all, having taken the table in
// it from a caller of its own -- still has the table there on the empty
// answer, and scans it again at 0x0056E728 with `cmp WORD PTR [ecx+eax*8],0x0`.
// That is fifty bytes past the call and behind two branches.
void* NFS_THISCALL Find_56e640Body(void* self, int key, int high, int low) {
    unsigned char* entry = static_cast<unsigned char*>(self);
    for (int i = 0; i < 0x140; ++i) {
        if (*reinterpret_cast<const short*>(entry) == key &&
            *reinterpret_cast<const signed char*>(entry + 3) == high &&
            *reinterpret_cast<const signed char*>(entry + 2) == low) {
            return entry;
        }
        entry += 8;
    }
    return nullptr;
}

NFS_KEEP_ECX_THISCALL_R(3, void*, Find_56e640, (void*, int, int, int),
                        Find_56e640Body)

// The first record of the same table whose leading word is zero.
void* NFS_THISCALL FindEmpty_56e690(void* self) {
    unsigned char* entry = static_cast<unsigned char*>(self);
    for (int i = 0; i < 0x140; ++i) {
        if (*reinterpret_cast<const unsigned short*>(entry) == 0) {
            return entry;
        }
        entry += 8;
    }
    return nullptr;
}

// Three stack arguments of which the first is never read -- the original
// takes it and drops it, and the operand of `ret` is what fixes the count at
// three. Zero and INT_MAX both mean "no answer".
bool NFS_STDCALL Less_56e6b0(void*, void* left, void* right) {
    const int value = At<int>(right, 0x10);
    if (value == 0 || value == 0x7fffffff) {
        return false;
    }
    return value < At<int>(left, 0x4);
}

// Five stack arguments, of which only the fifth is read. As above, the count
// comes from `ret 0x14` and not from the body.
bool NFS_STDCALL HasField_56e7a0(void*, void*, void*, void*, void* subject) {
    return At<void*>(subject, 0xbc) != nullptr;
}

// Scan of 0xC0-byte records, count at +0x600, key at +0x04 of each record.
// The answer is the record, and zero when nothing matched -- note that the
// record index is rebuilt from the counter (`i * 3 * 64`) rather than kept as
// a pointer, so a match at index 0 answers the object itself.
void* NFS_THISCALL Lookup_56e8b0(void* self, const void* key) {
    const int count = At<int>(self, 0x600);
    unsigned char* field = static_cast<unsigned char*>(self) + 0x4;
    for (int i = 0; i < count; ++i) {
        if (*reinterpret_cast<const void* const*>(field) == key) {
            return static_cast<unsigned char*>(self) + i * 0xc0;
        }
        field += 0xc0;
    }
    return nullptr;
}

// The same scan over the same records, keyed on +0x00 instead of +0x04.
void* NFS_THISCALL Lookup_56e8f0(void* self, const void* key) {
    const int count = At<int>(self, 0x600);
    unsigned char* field = static_cast<unsigned char*>(self);
    for (int i = 0; i < count; ++i) {
        if (*reinterpret_cast<const void* const*>(field) == key) {
            return static_cast<unsigned char*>(self) + i * 0xc0;
        }
        field += 0xc0;
    }
    return nullptr;
}

// A comparator. Each side scores two if its integer at +0x20 of the object
// behind +0x08, scaled by the float at 0x00890984, equals the float at
// 0x00890968 -- which holds zero, so the test is really "is the field zero",
// but the multiply is what the original computes and NaN is not reachable
// from an integer anyway. One more point goes to whichever side has the
// larger value at +0x4C, the right side taking it on a tie. The answer is
// zero when the right score is below the left one and one otherwise; the
// index into both field arrays is the global at 0x0091CF98.
int Compare_56e930(void* left, void* right) {
    const unsigned index = Global<const unsigned>(NFS_AT(bss_0091CF98));
    void* const first = At<void*>(left, 0x8);
    void* const second = At<void*>(right, 0x8);
    const float scale = Global<const float>(NFS_AT(sharedQuarterMillisecond));
    const float zero = Global<const float>(NFS_AT(sharedFloatZero));

    int leftScore = 0;
    if (zero == static_cast<float>(At<int>(first, 0x20 + index * 4)) * scale) {
        leftScore = 2;
    }
    int rightScore = 0;
    if (zero == static_cast<float>(At<int>(second, 0x20 + index * 4)) * scale) {
        rightScore = 2;
    }

    if (At<int>(first, 0x4c + index * 4) > At<int>(second, 0x4c + index * 4)) {
        ++leftScore;
    } else {
        ++rightScore;
    }
    return rightScore < leftScore ? 0 : 1;
}

// Add to one slot of a dword array. Slot zero reaches the same word through a
// different instruction sequence in the original; the branch is kept because
// it is what the original does, not because the two paths differ.
void NFS_THISCALL Add_56e9d0(void* self, unsigned slot, int amount) {
    if (slot != 0) {
        At<int>(self, slot * 4) += amount;
    } else {
        At<int>(self, 0) += amount;
    }
}

// A jump table of seven entries that hands every index straight back, with 2
// standing in both for index 2 and for everything above 6. The table was read
// out of the image to be sure of it: the entries for 0..6 land on
// `mov eax,<index>` and the out-of-range arm lands on the same `mov eax,2`
// the table's third entry points at. The comparison is unsigned.
//
// 0x0056EC20 is the same function again -- MSVC emitted it twice, table and
// all -- so both addresses are replaced by this one body.
unsigned Identity_56ebc0(unsigned value) {
    return value <= 6 ? value : 2u;
}

void* NFS_THISCALL Clear_56ec80(void* self) {
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    return self;
}

// Is any of the 0xC8 records of 0x14 bytes free, free meaning -1 in its
// leading dword.
bool NFS_THISCALL AnyFree_56ed10(void* self) {
    const unsigned char* entry = static_cast<const unsigned char*>(self);
    for (int i = 0; i < 0xc8; ++i) {
        if (*reinterpret_cast<const int*>(entry) == -1) {
            return true;
        }
        entry += 0x14;
    }
    return false;
}

// The same question over a second table: 0x4B records of 0x198 bytes starting
// at +0x1134, free meaning 0xFF in the leading byte.
bool NFS_THISCALL AnyFree_56ed30(void* self) {
    const unsigned char* entry = static_cast<const unsigned char*>(self) + 0x1134;
    for (int i = 0; i < 0x4b; ++i) {
        if (*entry == 0xff) {
            return true;
        }
        entry += 0x198;
    }
    return false;
}

void* NFS_THISCALL Construct_56ed70(void* self, unsigned char value) {
    At<unsigned>(self, 0x0) = NFS_AT_INT(rdata_008A071C, 0x4);
    static_cast<Class_008A071C*>(self)->field_4 = value;
    return self;
}

// Four entries of vtable_008A071C. They are in a vtable but the object comes
// in on the stack, not in ecx, and each cleans up its own four bytes -- so
// stdcall and not thiscall.
unsigned NFS_STDCALL Get_56edc0(void* subject) {
    return At<unsigned>(subject, 0x10);
}

unsigned NFS_STDCALL Get_56ee10(void* subject) {
    return At<unsigned short>(subject, 0x14);
}

unsigned NFS_STDCALL Get_56ee60(void* subject) {
    return At<unsigned short>(subject, 0x16);
}

unsigned NFS_STDCALL Test_56eeb0(void* subject) {
    return At<unsigned char>(subject, 0x4) != 0 ? 1u : 0u;
}

void* NFS_THISCALL Construct_56ef10(void* self, unsigned char value) {
    At<unsigned>(self, 0x0) = NFS_AT_INT(rdata_008A071C, 0x2c);
    static_cast<Class_008A071C*>(self)->field_4 = value;
    return self;
}

// -1 into the leading dword of every one of 0xC8 records of 0x14 bytes: the
// free state 0x0056ED10 looks for.
void NFS_THISCALL Reset_56efb0(void* self) {
    unsigned char* entry = static_cast<unsigned char*>(self);
    for (int i = 0; i < 0xc8; ++i) {
        *reinterpret_cast<int*>(entry) = -1;
        entry += 0x14;
    }
}

// The free state 0x0056ED30 looks for, over the same table it scans.
void NFS_THISCALL Reset_56efd0(void* self) {
    unsigned char* entry = static_cast<unsigned char*>(self) + 0x1134;
    for (int i = 0; i < 0x4b; ++i) {
        *entry = 0xff;
        entry += 0x198;
    }
}

void NFS_THISCALL Reset_56eff0(void* self) {
    unsigned char* entry = static_cast<unsigned char*>(self) + 0x8728;
    for (int i = 0; i < 0x19; ++i) {
        *entry = 0xff;
        entry += 0x38;
    }
}

void* NFS_THISCALL Init_56f140(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x0) = 0xffffffff;
    At<unsigned char>(self, 0x10) = 0xff;
    At<unsigned char>(self, 0x11) = 0xff;
    At<unsigned>(self, 0xc) = 0;
    return self;
}

// Three dwords copied from +0x04 onwards; +0x00 is left alone on both sides.
void* NFS_THISCALL CopyTail_56f160(void* self, void* source) {
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(self, 0xc) = At<unsigned>(source, 0xc);
    return self;
}

// 0x116 bytes of 0xFF at the front -- 0x45 dwords and a trailing word, which
// is why the fill hands its end pointer back -- then zeroes at +0x118 and
// +0x138, and two more dwords at the end. +0x116 and +0x117 are not touched.
void NFS_THISCALL Init_56f1b0(void* self) {
    auto* const fecustomizationrecord = static_cast<::nfs::frontend::FECustomizationRecord*>(self);
    void* const tail = FillDwords(self, 0xffffffff, 0x45);
    *static_cast<unsigned short*>(tail) = 0xffff;

    fecustomizationrecord->field_118 = 0;
    fecustomizationrecord->field_11c = 0;
    fecustomizationrecord->field_120 = 0;
    fecustomizationrecord->field_124 = 0;
    fecustomizationrecord->field_128 = 0;
    fecustomizationrecord->field_12c = 0;
    fecustomizationrecord->field_130 = 0;
    fecustomizationrecord->field_134 = 0;

    FillDwords(static_cast<unsigned char*>(self) + 0x138, 0, 0x15);
    fecustomizationrecord->field_18c = 0;
    fecustomizationrecord->field_190 = 0;
}

// A constructor. +0x01 is deliberately not among the fields it sets.
void NFS_THISCALL FECareerRecord_Default(void* self) {
    At<unsigned char>(self, 0x0) = 0xff;
    At<unsigned char>(self, 0x2) = 3;
    At<unsigned char>(self, 0x3) = 0;
    At<unsigned char>(self, 0x4) = 0;
    At<unsigned char>(self, 0x5) = 0;
    At<unsigned char>(self, 0x6) = 0;
    At<unsigned short>(self, 0x8) = 0;
    At<unsigned char>(self, 0x7) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned short>(self, 0x14) = 0;
    At<unsigned short>(self, 0x16) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
}

// The counters of 0x0056F410 again, at +0x18 this time, taken back down one
// per standing bit, and the running total at +0x16 down by one whatever the
// bits say.
void NFS_THISCALL FECareerRecord_WaiveIncractions(void* self, unsigned char flags) {
    if ((flags & 0x08) != 0) {
        --At<unsigned short>(self, 0x1e);
    }
    if ((flags & 0x20) != 0) {
        --At<unsigned short>(self, 0x22);
    }
    if ((flags & 0x10) != 0) {
        --At<unsigned short>(self, 0x20);
    }
    if ((flags & 0x80) != 0) {
        --At<unsigned short>(self, 0x26);
    }
    if ((flags & 0x02) != 0) {
        --At<unsigned short>(self, 0x1a);
    }
    if ((flags & 0x04) != 0) {
        --At<unsigned short>(self, 0x1c);
    }
    if ((flags & 0x40) != 0) {
        --At<unsigned short>(self, 0x24);
    }
    if ((flags & 0x01) != 0) {
        --At<unsigned short>(self, 0x18);
    }
    --At<unsigned short>(self, 0x16);
}

// The eight counters at +0x18 added into the eight at +0x28 and then cleared.
// The clear is four dwords over the same sixteen bytes.
void NFS_THISCALL FECareerRecord_ServeAllIncractions(void* self) {
    At<unsigned short>(self, 0x28) += At<unsigned short>(self, 0x18);
    At<unsigned short>(self, 0x2a) += At<unsigned short>(self, 0x1a);
    At<unsigned short>(self, 0x2c) += At<unsigned short>(self, 0x1c);
    At<unsigned short>(self, 0x2e) += At<unsigned short>(self, 0x1e);
    At<unsigned short>(self, 0x30) += At<unsigned short>(self, 0x20);
    At<unsigned short>(self, 0x32) += At<unsigned short>(self, 0x22);
    At<unsigned short>(self, 0x34) += At<unsigned short>(self, 0x24);
    At<unsigned short>(self, 0x36) += At<unsigned short>(self, 0x26);
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
}

void NFS_THISCALL CopyBlock_56f9a0(void* self, void* source) {
    MoveDwords(static_cast<unsigned char*>(self) + 0x30, source, 0x10);
}

// Four numbers into one dword: the fourth goes in at the top and the first
// three are halved into the bytes below it. Two things are load-bearing. The
// halving is a signed division by two -- `cdq; sub; sar` -- so it truncates
// towards zero rather than shifting a negative number down. And the halves go
// in with `or` and nothing else: a half wider than a byte spills upwards into
// the neighbour, and masking it here would be a repair the original does not
// make.
unsigned Pack_56fa90(int first, int second, int third, int fourth) {
    unsigned packed = static_cast<unsigned>(fourth) << 8;
    packed |= static_cast<unsigned>(first / 2);
    packed <<= 8;
    packed |= static_cast<unsigned>(second / 2);
    packed <<= 8;
    packed |= static_cast<unsigned>(third / 2);
    return packed;
}

// Zero answers zero; everything else answers a power of two, four for 1..3
// and doubling with every bit above that. The original starts at two and
// shifts once per remaining bit of (value-1)/2.
unsigned RoundToPower_56fac0(unsigned value) {
    if (value == 0) {
        return 0;
    }
    unsigned remaining = (value - 1) >> 1;
    unsigned result = 2;
    if (remaining == 0) {
        return result;
    }
    do {
        remaining >>= 1;
        result <<= 1;
    } while (remaining != 0);
    return result;
}

unsigned NFS_STDCALL Get_56fd10(void* subject) {
    return At<unsigned>(subject, 0x58);
}

// Record number to record address: 0xB0 bytes apiece, the array starting at
// +0x10. The index arrives as a word.
void* NFS_THISCALL RecordAt_56fd60(void* self, unsigned short index) {
    return static_cast<unsigned char*>(self) + index * 0xb0 + 0x10;
}

// The stamp at 0x0091D90C goes in whether or not the value changes; the
// original writes it first and unconditionally.
void NFS_THISCALL Store_56fd80(void* /*self*/, unsigned value) {
    Global<unsigned>(NFS_AT(bss_0091D90C)) = 0xc97423f0;
    Global<unsigned>(NFS_AT(bss_0091CFAC)) = value;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056d370, nfs::frontend::Init_56d370);
NFS_DIAGNOSTIC_CODE(0x0056d370, nfs::frontend::Init_56d370);
NFS_BIND_CODE(0x0056d3a0, nfs::frontend::WriteIfItFits_56d3a0);
NFS_DIAGNOSTIC_CODE(0x0056d3a0, nfs::frontend::WriteIfItFits_56d3a0);
NFS_BIND_CODE(0x0056d3d0, nfs::frontend::ReadIfItFits_56d3d0);
NFS_DIAGNOSTIC_CODE(0x0056d3d0, nfs::frontend::ReadIfItFits_56d3d0);
NFS_BIND_CODE(0x0056d400, nfs::frontend::Construct_56d400);
NFS_DIAGNOSTIC_CODE(0x0056d400, nfs::frontend::Construct_56d400);
// 0x0056D430 is replaced in frontend/frontendleaves.cpp.
// See show.cpp for the implementation at 0x0056D500.
NFS_BIND_CODE(0x0056d5a0, nfs::frontend::Init_56d5a0);
NFS_DIAGNOSTIC_CODE(0x0056d5a0, nfs::frontend::Init_56d5a0);
NFS_BIND_CODE(0x0056d7a0, nfs::frontend::SubtractClamped_56d7a0);
NFS_DIAGNOSTIC_CODE(0x0056d7a0, nfs::frontend::SubtractClamped_56d7a0);
NFS_BIND_CODE(0x0056d7c0, nfs::frontend::SetFlag_56d7c0);
NFS_DIAGNOSTIC_CODE(0x0056d7c0, nfs::frontend::SetFlag_56d7c0);
NFS_BIND_CODE(0x0056d7f0, nfs::frontend::Pick_56d7f0);
NFS_DIAGNOSTIC_CODE(0x0056d7f0, nfs::frontend::Pick_56d7f0);
NFS_BIND_CODE(0x0056db40, nfs::frontend::Clear_56db40);
NFS_DIAGNOSTIC_CODE(0x0056db40, nfs::frontend::Clear_56db40);
NFS_BIND_CODE(0x0056de70, nfs::frontend::Pick_56de70);
NFS_DIAGNOSTIC_CODE(0x0056de70, nfs::frontend::Pick_56de70);
NFS_BIND_CODE(0x0056dff0, nfs::frontend::Matches_56dff0);
NFS_DIAGNOSTIC_CODE(0x0056dff0, nfs::frontend::Matches_56dff0);
NFS_BIND_CODE(0x0056e160, nfs::frontend::Clear_56e160);
NFS_DIAGNOSTIC_CODE(0x0056e160, nfs::frontend::Clear_56e160);
NFS_BIND_CODE(0x0056e440, nfs::frontend::Host_56e440);
NFS_DIAGNOSTIC_CODE(0x0056e440, nfs::frontend::Host_56e440);
NFS_BIND_CODE(0x0056e460, nfs::frontend::Port_56e460);
NFS_DIAGNOSTIC_CODE(0x0056e460, nfs::frontend::Port_56e460);
NFS_BIND_CODE(0x0056e4f0, nfs::frontend::OnlineCreateUserSettings_Initialize);
NFS_DIAGNOSTIC_CODE(0x0056e4f0, nfs::frontend::OnlineCreateUserSettings_Initialize);
NFS_BIND_CODE(0x0056e540, nfs::frontend::FixDot);
NFS_DIAGNOSTIC_CODE(0x0056e540, nfs::frontend::FixDot);
NFS_BIND_CODE(0x0056e5b0, nfs::frontend::Init_56e5b0);
NFS_DIAGNOSTIC_CODE(0x0056e5b0, nfs::frontend::Init_56e5b0);
NFS_BIND_CODE(0x0056e5e0, nfs::frontend::Init_56e5e0);
NFS_DIAGNOSTIC_CODE(0x0056e5e0, nfs::frontend::Init_56e5e0);
NFS_BIND_CODE(0x0056e600, nfs::frontend::Count_56e600);
NFS_DIAGNOSTIC_CODE(0x0056e600, nfs::frontend::Count_56e600);
NFS_BIND_CODE(0x0056e640, nfs::frontend::Find_56e640);
NFS_DIAGNOSTIC_CODE(0x0056e640, nfs::frontend::Find_56e640);
NFS_BIND_CODE(0x0056e690, nfs::frontend::FindEmpty_56e690);
NFS_DIAGNOSTIC_CODE(0x0056e690, nfs::frontend::FindEmpty_56e690);
NFS_BIND_CODE(0x0056e6b0, nfs::frontend::Less_56e6b0);
NFS_DIAGNOSTIC_CODE(0x0056e6b0, nfs::frontend::Less_56e6b0);
NFS_BIND_CODE(0x0056e7a0, nfs::frontend::HasField_56e7a0);
NFS_DIAGNOSTIC_CODE(0x0056e7a0, nfs::frontend::HasField_56e7a0);
NFS_BIND_CODE(0x0056e8b0, nfs::frontend::Lookup_56e8b0);
NFS_DIAGNOSTIC_CODE(0x0056e8b0, nfs::frontend::Lookup_56e8b0);
NFS_BIND_CODE(0x0056e8f0, nfs::frontend::Lookup_56e8f0);
NFS_DIAGNOSTIC_CODE(0x0056e8f0, nfs::frontend::Lookup_56e8f0);
NFS_BIND_CODE(0x0056e930, nfs::frontend::Compare_56e930);
NFS_DIAGNOSTIC_CODE(0x0056e930, nfs::frontend::Compare_56e930);
NFS_BIND_CODE(0x0056e9d0, nfs::frontend::Add_56e9d0);
NFS_DIAGNOSTIC_CODE(0x0056e9d0, nfs::frontend::Add_56e9d0);
NFS_BIND_CODE(0x0056ebc0, nfs::frontend::Identity_56ebc0);
NFS_DIAGNOSTIC_CODE(0x0056ebc0, nfs::frontend::Identity_56ebc0);
NFS_BIND_CODE(0x0056ec20, nfs::frontend::Identity_56ebc0);
NFS_DIAGNOSTIC_CODE(0x0056ec20, nfs::frontend::Identity_56ebc0);
NFS_BIND_CODE(0x0056ec80, nfs::frontend::Clear_56ec80);
NFS_DIAGNOSTIC_CODE(0x0056ec80, nfs::frontend::Clear_56ec80);
NFS_BIND_CODE(0x0056ed10, nfs::frontend::AnyFree_56ed10);
NFS_DIAGNOSTIC_CODE(0x0056ed10, nfs::frontend::AnyFree_56ed10);
NFS_BIND_CODE(0x0056ed30, nfs::frontend::AnyFree_56ed30);
NFS_DIAGNOSTIC_CODE(0x0056ed30, nfs::frontend::AnyFree_56ed30);
NFS_BIND_CODE(0x0056ed70, nfs::frontend::Construct_56ed70);
NFS_DIAGNOSTIC_CODE(0x0056ed70, nfs::frontend::Construct_56ed70);
NFS_BIND_CODE(0x0056edc0, nfs::frontend::Get_56edc0);
NFS_DIAGNOSTIC_CODE(0x0056edc0, nfs::frontend::Get_56edc0);
NFS_BIND_CODE(0x0056ee10, nfs::frontend::Get_56ee10);
NFS_DIAGNOSTIC_CODE(0x0056ee10, nfs::frontend::Get_56ee10);
NFS_BIND_CODE(0x0056ee60, nfs::frontend::Get_56ee60);
NFS_DIAGNOSTIC_CODE(0x0056ee60, nfs::frontend::Get_56ee60);
NFS_BIND_CODE(0x0056eeb0, nfs::frontend::Test_56eeb0);
NFS_DIAGNOSTIC_CODE(0x0056eeb0, nfs::frontend::Test_56eeb0);
NFS_BIND_CODE(0x0056ef10, nfs::frontend::Construct_56ef10);
NFS_DIAGNOSTIC_CODE(0x0056ef10, nfs::frontend::Construct_56ef10);
NFS_BIND_CODE(0x0056efb0, nfs::frontend::Reset_56efb0);
NFS_DIAGNOSTIC_CODE(0x0056efb0, nfs::frontend::Reset_56efb0);
NFS_BIND_CODE(0x0056efd0, nfs::frontend::Reset_56efd0);
NFS_DIAGNOSTIC_CODE(0x0056efd0, nfs::frontend::Reset_56efd0);
NFS_BIND_CODE(0x0056eff0, nfs::frontend::Reset_56eff0);
NFS_DIAGNOSTIC_CODE(0x0056eff0, nfs::frontend::Reset_56eff0);
NFS_BIND_CODE(0x0056f140, nfs::frontend::Init_56f140);
NFS_DIAGNOSTIC_CODE(0x0056f140, nfs::frontend::Init_56f140);
NFS_BIND_CODE(0x0056f160, nfs::frontend::CopyTail_56f160);
NFS_DIAGNOSTIC_CODE(0x0056f160, nfs::frontend::CopyTail_56f160);
NFS_BIND_CODE(0x0056f1b0, nfs::frontend::Init_56f1b0);
NFS_DIAGNOSTIC_CODE(0x0056f1b0, nfs::frontend::Init_56f1b0);
NFS_BIND_CODE(0x0056f750, nfs::frontend::FECareerRecord_Default);
NFS_DIAGNOSTIC_CODE(0x0056f750, nfs::frontend::FECareerRecord_Default);
NFS_BIND_CODE(0x0056f840, nfs::frontend::FECareerRecord_WaiveIncractions);
NFS_DIAGNOSTIC_CODE(0x0056f840, nfs::frontend::FECareerRecord_WaiveIncractions);
NFS_BIND_CODE(0x0056f890, nfs::frontend::FECareerRecord_ServeAllIncractions);
NFS_DIAGNOSTIC_CODE(0x0056f890, nfs::frontend::FECareerRecord_ServeAllIncractions);
NFS_BIND_CODE(0x0056f9a0, nfs::frontend::CopyBlock_56f9a0);
NFS_DIAGNOSTIC_CODE(0x0056f9a0, nfs::frontend::CopyBlock_56f9a0);
NFS_BIND_CODE(0x0056fa90, nfs::frontend::Pack_56fa90);
NFS_DIAGNOSTIC_CODE(0x0056fa90, nfs::frontend::Pack_56fa90);
NFS_BIND_CODE(0x0056fac0, nfs::frontend::RoundToPower_56fac0);
NFS_DIAGNOSTIC_CODE(0x0056fac0, nfs::frontend::RoundToPower_56fac0);
NFS_BIND_CODE(0x0056fd10, nfs::frontend::Get_56fd10);
NFS_DIAGNOSTIC_CODE(0x0056fd10, nfs::frontend::Get_56fd10);
// 0x0056FD60 is replaced in frontend/frontendleaves.cpp.
NFS_BIND_CODE(0x0056fd80, nfs::frontend::Store_56fd80);
NFS_DIAGNOSTIC_CODE(0x0056fd80, nfs::frontend::Store_56fd80);
