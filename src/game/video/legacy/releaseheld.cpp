#include "game/audio/state/audio_clock_state.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/scalar/transcendentals.h"
#include "game/net/legacy/class_008c24f4.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_frame_filter_tables.h"
#include "game/video/vp6/vp6_mmx_edge_limits.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
}  // namespace nfs::audio


// ClearObject, ClearSelectedEntry, FindSlotByIdentifier, FoldSignedOffset and others, EA library unit 14.

// Batch 15, the short end of the stretch above 0x007F0000.
//
// Nothing here belongs together by subject: the band is a slice of the address
// space, not of the game, and MSVC laid translation units down one after the
// other. What the bodies do share is that each of them is small enough to be
// read whole, and that none of them touches memory the caller does not own.
//
// Two of them (0x008187BB and 0x00816905) are hand-written SIMD in the
// original -- one SSE2, one MMX -- and both compute the same thing: eight rows
// of eight bytes widened to eight unsigned words each. Widening is not a fill
// and not a copy, so writing it out scalar cannot turn into a runtime call,
// and scalar is strictly safer here: the MMX one leaves the x87 tag word
// dirty and ours does not.

namespace nfs::video {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007F8860 -- store one word at +0x08 of the object in ecx.
//
//     push ebp; mov ebp,esp; mov eax,[ebp+8]; mov [ecx+8],eax; pop ebp; ret 4
//
// `ret 4` with one stack argument and ecx read without being written: thiscall
// with a single argument. Nothing is returned -- eax holds the value that was
// just stored, but that is the argument the caller passed in, not an answer.
// ---------------------------------------------------------------------------
void NFS_THISCALL SetWordAt8_7f8860(void* self, unsigned value) {
    At<unsigned>(self, 0x08) = value;
}

// ---------------------------------------------------------------------------
// 0x00820D85 -- read one byte out of the three-dimensional table at 0x0090C43D.
//
// cdecl, three arguments, `ret` with no operand. The index arithmetic is all
// `lea`:
//
//     eax = a*3;  eax = b + eax*2      -> b + 6a
//     eax = eax*3; byte[c + eax*2 + T] -> T[c + 6*(b + 6a)]
//
// so the table is [N][6][6] of bytes and the arguments arrive outermost first.
// The answer is the byte, zero-extended.
//
// The original's eight instructions touch eax and ecx and nothing else, and its
// only caller leans on that. sub_00821108 loads the handler array into edx at
// 0x008213CA, calls here, and reads edx back at 0x008213EC -- `mov edx, [ebx +
// edx*1]` -- to store it into the block at [esi+0x40]. Our body has to put the
// table address in a register (the address barrier below keeps the offsets off
// the literal, which `make consts` wants), and GCC picks edx: `mov $0x90c43d,
// %edx`. That turns the caller's read into [ebx + 0x90c43d], and the word it
// finds there lands in the slot the loop at 0x00820DA3 later calls through --
// which is where the 0xffffffff came from. Hence the thunk: three stack
// arguments, edx saved across the body and put back.
// ---------------------------------------------------------------------------
static unsigned LookupTriple_820d85Body(int a, int b, int c) {
    const unsigned char* table = reinterpret_cast<const unsigned char*>(NFS_ADDR(::nfs::audio::AudioVoiceLaneState().decodeRoutes));
    __asm__("" : "+r"(table));
    return table[c + 6 * (b + 6 * a)];
}

NFS_KEEP_EDX_CDECL_R(3, unsigned, LookupTriple_820d85, (int a, int b, int c),
                     LookupTriple_820d85Body)

// ---------------------------------------------------------------------------
// 0x00819BE2 -- recompute the two cached floats at +0x04 and +0x08 from the
// keyframe pair the byte counter at +0x03 selects.
//
// cdecl, one argument, `ret` with no operand. The pairs live at +0x18, eight
// bytes apart, value first and span second:
//
//     value = [self + 8*n + 0x18]
//     span  = [self + 8*n + 0x1C] - [self + 0x0C]
//
// and the body stores `value` at +0x04, then `span/value` at +0x08, then
// overwrites +0x08 with that quotient scaled by the constant at 0x009C1B54.
// The first store of the quotient is dead -- the second lands on the same four
// bytes -- but it is what the original does, and it is written out here so
// that a check comparing memory writes sees the same two.
//
// The division is `fdivrp st(1),st`, which is st(1) = st(0)/st(1) and not the
// other way round: the divisor is the value, the dividend is the span.
// ---------------------------------------------------------------------------
void RecomputeCachedRate_819be2Body(void* self) {
    const unsigned index = At<unsigned char>(self, 0x03);
    const float value = At<float>(self, 0x18 + 8u * index);
    const float span = At<float>(self, 0x1c + 8u * index) - At<float>(self, 0x0c);

    At<float>(self, 0x04) = value;
    const float rate = span / value;
    At<float>(self, 0x08) = rate;
    At<float>(self, 0x08) = rate * ::nfs::audio::AudioUpdateRate();
}

// The original writes eax and ecx and never touches edx, and its only caller
// carries a record pointer through the call in it: `mov BYTE PTR [edx+0x2],al`
// at 0x00819CB1, reached from both call sites. GCC takes edx as a scratch, so
// the body goes behind the thunk that puts it back. Found by `make regs`.
NFS_KEEP_EDX_CDECL(1, RecomputeCachedRate_819be2, (void*),
                   RecomputeCachedRate_819be2Body)

// ---------------------------------------------------------------------------
// 0x007FCABB -- the normal density.
//
//     exp(-(x - mean)^2 / (2*sigma^2)) / (sigma * sqrt(2*pi))
//
// cdecl, three doubles on the stack: sigma at +0x08, mean at +0x10, x at
// +0x18. `ret` with no operand, the answer on the x87 stack.
//
// The constant at 0x008C3898 is 2*pi as a double; the original takes its
// square root every call rather than keeping the product, and so do we.
//
// One habit of the original shows and is worth naming: `fst QWORD [ebp+0x18]`
// writes the difference back over its own third argument slot before squaring
// it. That slot belongs to the caller's frame and cdecl lets the callee use
// it as scratch; nothing reads the argument afterwards. Here it is an ordinary
// local.
// ---------------------------------------------------------------------------
namespace {

long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

double NormalDensity_7fcabb(double sigma, double mean, double x) {
    const double difference = x - mean;
    const double exponent = -(difference * difference / (sigma * sigma + sigma * sigma));
    const double scaled = static_cast<double>(math::Exponential(exponent));
    return scaled / (sigma * static_cast<double>(
        SquareRoot(NFS_OBJ(rdata_008C3898))));
}

// ---------------------------------------------------------------------------
// 0x008187BB and 0x00816905 -- widen eight rows of eight bytes to unsigned
// words.
//
// Both are cdecl with three arguments and `ret` with no operand, and both take
// the source first, the destination second and the source stride third. The
// destination stride is fixed at sixteen bytes, which is the eight words a row
// produces.
//
// 0x008187BB does it with SSE2: `movdqu` reads sixteen bytes but
// `punpcklbw xmm3,xmm0` keeps only the low eight of them, so the top half of
// every read is discarded. Reading eight bytes past what it uses is the
// original's business and not something worth reproducing -- a source buffer
// exactly 8*stride bytes long would fault under the original and does not
// under this.
//
// 0x00816905 does it with MMX and uses both halves of an eight-byte `movq`:
// `punpcklbw` writes the first four words, `punpckhbw` the next four. Same
// eight bytes in, same eight words out.
//
// Written out as eight scalar stores per row so that -O3 has nothing to fold
// into a runtime call; there is no widening memcpy for it to reach anyway.
// ---------------------------------------------------------------------------
namespace {

void WidenEightRows(const unsigned char* source, unsigned short* destination,
                    int stride) {
    for (int row = 0; row < 8; ++row) {
        destination[0] = source[0];
        destination[1] = source[1];
        destination[2] = source[2];
        destination[3] = source[3];
        destination[4] = source[4];
        destination[5] = source[5];
        destination[6] = source[6];
        destination[7] = source[7];
        source += stride;
        destination += 8;
    }
}

}  // namespace

void WidenRowsSse_8187bb(const unsigned char* source, unsigned short* destination,
                         int stride) {
    WidenEightRows(source, destination, stride);
}

void WidenRowsMmx_816905(const unsigned char* source, unsigned short* destination,
                         int stride) {
    WidenEightRows(source, destination, stride);
}

// ---------------------------------------------------------------------------
// 0x008129BE -- spread the low word of each quantiser's limit to four lanes.
//
// The source pointer at 0x009C67E0 selects a table of 64 DWORDs. Native
// reloads its low word before each lane store. The 64 rows end exactly at
// 0x009C66E0; the original cursor's final +2 lies outside that table.
// ---------------------------------------------------------------------------
void SpreadWordTable_8129be(void) {
    using LowWord = unsigned short __attribute__((may_alias));
    static_assert(Vp6MmxEdgeLimits::QuantiserCount == Vp6FrameFilterTables::QuantiserCount);
    const int* source = FrameFilterTables().selectedEdgeLimits;
    for (auto& row : MmxEdgeLimits().byQuantiser) {
        const auto& word = *reinterpret_cast<const volatile LowWord*>(source++);
        volatile unsigned short* const out = row;
        out[0] = word;
        out[1] = word;
        out[2] = word;
        out[3] = word;
    }
}

// ---------------------------------------------------------------------------
// 0x00804CC1 -- fold a signed offset into a half-open range and give the sign
// back.
//
// cdecl, two arguments, `ret` with no operand, answer in eax. Reading it is
// entirely a matter of naming the two conditional-negate idioms:
//
//     ecx = b >> 31                 the sign mask of b
//     eax = (ecx ^ b) - ecx         |b|
//     bl  = (|b| < 2a)              signed
//     ebx = bl * |b| - a            t - a, with t zero when |b| >= 2a
//     eax = -( (m^d) - m ) + ecx + a   where m = d >> 31, so a - |d|
//     eax = eax ^ ecx               negate again when b was negative
//
// The last line is the second half of `(x + mask) ^ mask`, which is -x for
// mask = -1 and x for mask = 0; the `+ ecx` two lines above it is the first
// half. So the answer is a - |t - a|, carrying the sign of b.
//
// Note that the clamp `|b| < 2a` is signed and the multiply is by a boolean:
// an out-of-range magnitude collapses to zero rather than saturating, and the
// answer for it is a - a = 0, signed.
// ---------------------------------------------------------------------------
int FoldSignedOffset_804cc1(int a, int b) {
    const int mask = b >> 31;
    const int magnitude = (mask ^ b) - mask;
    const int folded = (magnitude < a + a) ? magnitude : 0;
    const int distance = folded - a;
    const int spread = (distance < 0) ? -distance : distance;
    return ((a - spread) + mask) ^ mask;
}

// ---------------------------------------------------------------------------
// 0x00826838 -- find the slot whose record identifier matches the argument.
//
// cdecl, one argument, `ret` with no operand, answer in eax: the slot index,
// or -1.
//
// The table is 0x009C1F44, one pointer per slot, and the count is the byte at
// 0x009C205E -- read again on every turn, not cached, so a handler that grows
// the table mid-scan is seen. A null slot is skipped without consulting the
// record.
//
// The identifier is not the word at [slot] itself but what 0x0081F7CB makes of
// it: that routine masks the low byte, checks it against the count at
// 0x009C218C and the live flag at +0x6D of the 0x90-byte record it selects,
// and answers -8 for anything that fails. Comparing the argument against that
// rather than against the raw word is what makes a stale slot fail to match.
//
// 0x0081F7CB is cdecl with one argument and `ret` with no operand.
//
// The record at 0x00826838 in the database runs to 0x0082687B, but the body
// ends at the `ret` on 0x00826871. 0x00826872 is a lone `ret` and 0x00826873
// opens a two-instruction getter -- two more bodies packed against this one.
// Only 0x00826838..0x00826871 is replaced here.
// ---------------------------------------------------------------------------
int FindSlotByIdentifier_826838(int identifier) {
    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioSettingsState().page.format.streamSlotLimit)) == 0) {
        return -1;
    }

    const auto& table = ::nfs::audio::StreamCallbackSlots();
    int index = 0;
    do {
        void* const slot = reinterpret_cast<void*>(table[index]);
        if (slot != nullptr) {
            const int resolved = ::nfs::Named<int(int)>(&::nfs::audio::ValidateHandle_81f7cb)(
                *static_cast<int*>(slot));
            if (resolved == identifier) {
                return index;
            }
        }
        ++index;
    } while (index < static_cast<int>(Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioSettingsState().page.format.streamSlotLimit))));

    return -1;
}

// ---------------------------------------------------------------------------
// 0x007F5AC3 -- clear 104 bytes of the object in ecx and answer it.
//
// thiscall, no stack arguments, `ret` with no operand, `mov eax,edx` at the
// end so the object comes back. The bytes are unambiguous and worth spelling
// out, because what they say is surprising:
//
//     8b d1               mov edx,ecx
//     83 62 04 00         and dword [edx+0x04],0
//     83 4a 0c ff         or  dword [edx+0x0c],-1
//     57                  push edi
//     6a 1a               push 0x1a
//     c7 42 08 04000000   mov dword [edx+0x08],4
//     59                  pop ecx              ; count = 26
//     33 c0               xor eax,eax
//     8b fa               mov edi,edx          ; from the base, not past it
//     c7 02 f4248c00      mov dword [edx],0x008C24F4
//     f3 ab               rep stosd            ; 26 dwords = 104 bytes
//
// `rep stosd` starts at the base of the object, so it lands on every one of
// the four fields written above it -- including the 0x008C24F4 written one
// instruction earlier. Whatever the source looked like, the state this leaves
// is 104 zero bytes and nothing else, and that is what is written out here.
//
// Written as individual stores rather than a loop: at -O3 a loop would become
// memset, and the original makes no call there.
// ---------------------------------------------------------------------------
void* NFS_THISCALL ClearObject_7f5ac3(void* self) {
    auto* const obj = static_cast<::nfs::net::Class_008C24F4*>(self);
    obj->field_0 = 0u;
    obj->field_4 = 0u;
    obj->field_8 = 0u;
    obj->field_c = 0u;
    obj->field_10 = 0u;
    obj->field_14 = 0u;
    obj->field_18 = 0u;
    obj->field_1c = 0u;
    obj->field_20 = 0u;
    obj->field_24 = 0u;
    obj->field_28 = 0u;
    obj->field_2c = 0u;
    obj->field_30 = 0u;
    obj->field_34 = 0u;
    obj->field_38 = 0u;
    obj->field_3c = 0u;
    obj->field_40 = 0u;
    obj->field_44 = 0u;
    obj->field_48 = 0u;
    obj->field_4c = 0u;
    obj->field_50 = 0u;
    obj->field_54 = 0u;
    obj->field_58 = 0u;
    obj->field_5c = 0u;
    obj->field_60 = 0u;
    obj->field_64 = 0u;
    return self;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f8860, nfs::video::SetWordAt8_7f8860);
NFS_DIAGNOSTIC_CODE(0x007f8860, nfs::video::SetWordAt8_7f8860);
NFS_BIND_CODE(0x00820d85, nfs::video::LookupTriple_820d85);
NFS_DIAGNOSTIC_CODE(0x00820d85, nfs::video::LookupTriple_820d85);
NFS_BIND_CODE(0x00819be2, nfs::video::RecomputeCachedRate_819be2);
NFS_DIAGNOSTIC_CODE(0x00819be2, nfs::video::RecomputeCachedRate_819be2);
NFS_BIND_CODE(0x007fcabb, nfs::video::NormalDensity_7fcabb);
NFS_DIAGNOSTIC_CODE(0x007fcabb, nfs::video::NormalDensity_7fcabb);
NFS_BIND_CODE(0x008187bb, nfs::video::WidenRowsSse_8187bb);
NFS_DIAGNOSTIC_CODE(0x008187bb, nfs::video::WidenRowsSse_8187bb);
NFS_BIND_CODE(0x00816905, nfs::video::WidenRowsMmx_816905);
NFS_DIAGNOSTIC_CODE(0x00816905, nfs::video::WidenRowsMmx_816905);
NFS_BIND_CODE(0x008129be, nfs::video::SpreadWordTable_8129be);
NFS_DIAGNOSTIC_CODE(0x008129be, nfs::video::SpreadWordTable_8129be);
NFS_BIND_CODE(0x00804cc1, nfs::video::FoldSignedOffset_804cc1);
NFS_DIAGNOSTIC_CODE(0x00804cc1, nfs::video::FoldSignedOffset_804cc1);
NFS_BIND_CODE(0x00826838, nfs::video::FindSlotByIdentifier_826838);
NFS_DIAGNOSTIC_CODE(0x00826838, nfs::video::FindSlotByIdentifier_826838);
NFS_BIND_CODE(0x007f5ac3, nfs::video::ClearObject_7f5ac3);
NFS_DIAGNOSTIC_CODE(0x007f5ac3, nfs::video::ClearObject_7f5ac3);
