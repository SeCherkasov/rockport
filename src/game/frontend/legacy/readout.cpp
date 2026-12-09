#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/widgets/festring.h"
#include "game/text/percent_text.h"
#include "core/original_data/location.h"
#include "game/text/game_language.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1af8.h"
#include "game/frontend/legacy/class_008a1b30.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL FEKeyboard_UpdateVisuals(void* self);
void NFS_THISCALL SettleTraxHud_58d670(void* self);
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend



// The 0x00595560..0x005961C7 block: the text side of one on-screen readout and
// the handful of switches that drive it.
//
// Two shapes carry most of it. The first is a describe method reached through a
// vtable: it prints one field of the object into the record at +0x2C, then asks
// whether the number at +0x58 (a count in units of 1/4000, which is what the
// constructors below store there) is worth printing at all. When it is not, the
// two records at +0x4C and +0x30 are given a text by name hash through
// 0x00515C00 instead; when it is, the number goes through 0x006547A0 into
// thirty-two bytes of the frame and that text is printed under a format that
// differs from one address to the next -- which is the only thing the template
// takes as a parameter.
//
// The second shape is a constructor: it runs 0x005951E0 over the first three
// arguments, writes its own vtable over the one that left, and puts the last
// three arguments at +0x54, +0x58 and +0x5C. Two of the three scale the fifth
// argument by 4000 and round it before it lands at +0x58; the third stores all
// three words as they came.
//
namespace nfs::frontend {
void* NFS_THISCALL Construct_5951e0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth);
}  // namespace nfs::frontend


namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A float the original names by address rather than by value.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A format string, likewise.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x007C4B80 is the CRT's _ftol: it truncates st(0) toward zero and the callers
// here keep only eax. A conversion to long long spells that rounding, so the
// call is written as the conversion it stands for rather than through a naked
// helper whose argument has no C++ spelling.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

// A record's text set from a printf format. 0x00515D70 is ours -- the body is
// in src/game/frontend/legacy/movie.cpp -- so the call by address here names the code
// that lives there.
using StoreFormattedFn = int(void*, const char*, ...);

// A record's text set from a name hash, and the two flag bits that go with it.
void SetTextByHash(void* record, unsigned hash) {
    ::nfs::Named<void(void*, unsigned)>(&::nfs::frontend::PublishField_515c00)(record, hash);
}

// A number turned into text in a caller-supplied buffer. `this` is the address
// of the number, not the number.
void FormatNumber(int* value, char* destination) {
    ::nfs::CodeAt<void NFS_THISCALL(int*, char*, int)>(0x006547a0u)(value,
                                                                 destination, 0);
}

// The refresh every one of the switches below ends in.
void Refresh(void* self) {
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::FEKeyboard_UpdateVisuals)(self);
}

}  // namespace

// 0x00595560 and 0x00595930, vtable slots. The count at +0x54 is printed
// straight; then two questions are asked in turn about the number at +0x58 and
// the one at +0x5C, and each has its own name hash for the answer "nothing to
// show". Only when both fail does the number at +0x58 become text, and the
// format that text is printed under is what separates the two addresses.
//
// The comparisons are the original's, written as the original wrote them: the
// integer at +0x5C against -1.0f, and the one at +0x58 scaled by 1/4000 against
// zero. `fucompp` under `test ah,0x44 / jp` takes the jump on "not equal or
// unordered", so the equal case is the one that falls through.
template <auto TailFormat>
void NFS_THISCALL Describe(void* self) {
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x2c),
                                              Text(NFS_AT(rdata_0089D748, 0x1c)),
                                              At<int>(self, 0x54));

    if (Constant(NFS_AT(earlySharedFloatNegativeOne)) == static_cast<long double>(At<int>(self, 0x5c))) {
        SetTextByHash(At<void*>(self, 0x4c), 0x5d82dba2u);
        SetTextByHash(At<void*>(self, 0x30), 0x5d82dba2u);
        return;
    }

    if (Constant(NFS_AT(sharedFloatZero)) ==
        static_cast<long double>(At<int>(self, 0x58)) * Constant(NFS_AT(sharedQuarterMillisecond))) {
        SetTextByHash(At<void*>(self, 0x4c), 0x0fc1bf40u);
        SetTextByHash(At<void*>(self, 0x30), 0x0fc1bf40u);
        return;
    }

    ::nfs::frontend::FEString::Format(At<void*>(self, 0x4c),
                                              Text(NFS_AT(rdata_0089D748, 0x1c)),
                                              At<int>(self, 0x5c));

    char text[0x20];
    FormatNumber(&At<int>(self, 0x58), text);
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x30),
                                              Text(TailFormat.Address()), text);
}

// 0x005956F0, a vtable slot of the same family. Two things set it apart. The
// number printed first is not the field but (field + 1) * 20, and it carries a
// suffix chosen from the mode word at 0x008F41C0: five of its values take the
// one with a leading space, everything else takes the bare one. Then only the
// second of the two questions above is asked.
void NFS_THISCALL Describe_5956f0(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1AF8*>(self);
    const int mode = __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current());
    const char* suffix = ::nfs::text::PercentSuffix();
    if (mode == 7 || mode == 13 || mode == 1 || mode == 2 || mode == 6) {
        suffix = ::nfs::text::SpacedPercentSuffix();
    }

    ::nfs::frontend::FEString::Format(object->field_2c,
                                              ::nfs::text::IntegerWithSuffixFormat(),
                                              (object->field_54 + 1) * 20,
                                              suffix);

    if (Constant(NFS_AT(sharedFloatZero)) ==
        static_cast<long double>(object->field_58) * Constant(NFS_AT(sharedQuarterMillisecond))) {
        SetTextByHash(object->field_4c, 0x0fc1bf40u);
        SetTextByHash(object->field_30, 0x0fc1bf40u);
        return;
    }

    ::nfs::frontend::FEString::Format(object->field_4c,
                                              Text(NFS_AT(rdata_0089D748, 0x1c)),
                                              object->field_5c);

    char text[0x20];
    FormatNumber(&object->field_58, text);
    ::nfs::frontend::FEString::Format(object->field_30,
                                              Text(NFS_AT(singleStringFormat)), text);
}

// 0x00595800, the same family again, but +0x58 holds a float here rather than a
// count, and the one question asked is whether that float is zero. What follows
// is a unit conversion: the byte at +0x3B of the object hanging off
// 0x0091CF90 picks 3.6 or 2.236989975, and the product is printed with no
// fraction digits. The original rounds the product to single precision on its
// way to the stack, which is why it is held in a float here and widened only
// where the format demands a double.
void NFS_THISCALL Describe_595800(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1B30*>(self);
    ::nfs::frontend::FEString::Format(object->field_2c,
                                              Text(NFS_AT(rdata_0089D748, 0x1c)),
                                              object->field_54);

    if (object->field_58 == Constant(NFS_AT(sharedFloatZero))) {
        SetTextByHash(object->field_4c, 0x0fc1bf40u);
        SetTextByHash(object->field_30, 0x0fc1bf40u);
        return;
    }

    void* const settings =
        At<void*>(*reinterpret_cast<void**>(NFS_AT_INT(bss_0091CF90)), 0x10);
    const float scaled = object->field_58 *
                         (At<unsigned char>(settings, 0x3b) == 1u
                              ? Constant(NFS_AT(sharedKilometresPerHourPerMetrePerSecond))
                              : Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond)));

    ::nfs::frontend::FEString::Format(object->field_4c,
                                              Text(NFS_AT(rdata_0089D748, 0x1c)),
                                              object->field_5c);
    ::nfs::frontend::FEString::Format(object->field_30,
                                              Text(NFS_AT(rdata_008A1B68)),
                                              static_cast<double>(scaled));
}

// 0x00595670 and 0x005958E0. The base constructor takes three of the six
// arguments and a fourth that is always zero; the vtable it writes at +0x00 is
// then overwritten with this one's. The fifth argument arrives as a float and
// is stored as a count in units of 1/4000 -- scaled by 4000, a half added for
// the rounding _ftol does not do, and truncated. `this` comes back in eax.
template <auto Vtable>
void* NFS_THISCALL ConstructScaled(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth, float fifth,
                                   unsigned sixth) {
    ::nfs::frontend::Construct_5951e0(self, first, second, third, 0u);
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned>(self, 0x54) = fourth;
    At<int>(self, 0x58) = TruncateToInt(static_cast<long double>(fifth) *
                                            Constant(NFS_AT(sharedFloat4000)) +
                                        Constant(NFS_AT(sharedGeneralHalf)));
    At<unsigned>(self, 0x5c) = sixth;
    return self;
}

// 0x005957C0, the same constructor without the scaling: the last three
// arguments are stored as the words they arrived as.
void* NFS_THISCALL Construct_5957c0(void* self, unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth) {
    ::nfs::frontend::Construct_5951e0(self, first, second, third, 0u);
    At<unsigned>(self, 0x54) = fourth;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1970, 0x1c0);
    At<unsigned>(self, 0x58) = fifth;
    At<unsigned>(self, 0x5c) = sixth;
    return self;
}

// 0x00595E80. A stamp at +0x2C that is neither zero nor 0x7FFFFFFF gates a
// rebuild. Outside mode 3 the rebuild waits: the elapsed count at 0x00925B14
// scaled by 1/4000 has to have reached five before 0x0058D670 runs. The four
// stack words the `ret 0x10` accounts for are never read.
void NFS_THISCALL MaybeRebuild_595e80(void* self, unsigned, unsigned, unsigned,
                                      unsigned) {
    const unsigned stamp = At<unsigned>(self, 0x2c);
    if (stamp == 0u || stamp == 0x7fffffffu) {
        return;
    }

    if (*reinterpret_cast<const int*>(NFS_AT_INT(publishedGameFlow, 0x20)) != 3) {
        const int elapsed = static_cast<int>(
            *reinterpret_cast<const unsigned*>(NFS_AT_INT(publishedWallClockTicks)) - stamp);
        // `fcomp` sets C0 when st(0) is below the operand and on unordered
        // alike, and the original skips the call on either. Spelled as the
        // negation of `>=` so that an unordered pair skips it here too.
        if (!(static_cast<long double>(elapsed) * Constant(NFS_AT(sharedQuarterMillisecond)) >=
              Constant(NFS_AT(rdata_0089F298)))) {
            return;
        }
    }

    // 0x0058D670 is ours now -- frontend/traxhud.cpp,
    // SettleTraxHud_58d670. It is still reached by address rather than by
    // name, because the original reaches it by address: whatever stands
    // there is what the rest of the game gets.
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::SettleTraxHud_58d670)(self);
}

// 0x00596170. The neighbouring switch: flip +0x39, and force it off in mode 3.
void NFS_THISCALL Toggle_596170(void* self) {
    At<unsigned char>(self, 0x39) ^= 1u;
    if (At<unsigned>(self, 0x328) == 3u) {
        At<unsigned char>(self, 0x39) = 0u;
    }

    Refresh(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595560, nfs::frontend::Describe<NFS_COPY_LOCATION(singleStringFormat)>);
NFS_DIAGNOSTIC_CODE(0x00595560, nfs::frontend::Describe<NFS_COPY_LOCATION(singleStringFormat)>);
NFS_BIND_CODE(0x00595670, nfs::frontend::ConstructScaled<NFS_COPY_LOCATION(rdata_008A1970, 0x188)>);
NFS_DIAGNOSTIC_CODE(0x00595670, nfs::frontend::ConstructScaled<NFS_COPY_LOCATION(rdata_008A1970, 0x188)>);
NFS_BIND_CODE(0x005956f0, nfs::frontend::Describe_5956f0);
NFS_DIAGNOSTIC_CODE(0x005956f0, nfs::frontend::Describe_5956f0);
NFS_BIND_CODE(0x005957c0, nfs::frontend::Construct_5957c0);
NFS_DIAGNOSTIC_CODE(0x005957c0, nfs::frontend::Construct_5957c0);
NFS_BIND_CODE(0x00595800, nfs::frontend::Describe_595800);
NFS_DIAGNOSTIC_CODE(0x00595800, nfs::frontend::Describe_595800);
NFS_BIND_CODE(0x005958e0, nfs::frontend::ConstructScaled<NFS_COPY_LOCATION(rdata_008A1B70)>);
NFS_DIAGNOSTIC_CODE(0x005958e0, nfs::frontend::ConstructScaled<NFS_COPY_LOCATION(rdata_008A1B70)>);
NFS_BIND_CODE(0x00595930, nfs::frontend::Describe<NFS_COPY_LOCATION(rdata_008A1B70, 0x38)>);
NFS_DIAGNOSTIC_CODE(0x00595930, nfs::frontend::Describe<NFS_COPY_LOCATION(rdata_008A1B70, 0x38)>);
NFS_BIND_CODE(0x00595e80, nfs::frontend::MaybeRebuild_595e80);
NFS_DIAGNOSTIC_CODE(0x00595e80, nfs::frontend::MaybeRebuild_595e80);
NFS_BIND_CODE(0x00596170, nfs::frontend::Toggle_596170);
NFS_DIAGNOSTIC_CODE(0x00596170, nfs::frontend::Toggle_596170);
