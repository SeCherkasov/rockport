#include "game/init/build_locale_data.h"
#include "game/init/build_identity_storage.h"
#include "game/init/original_data/split_record_addresses.h"
#include "game/init/build_identity.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/init/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::init {
namespace {
template <class T> volatile T& State(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
#define BUILD_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
}  // namespace

unsigned BuildIdentity::ReadRegion() {
    const int initialized = State<int>(NFS_AT(data_008FB574));
    // Native reads the region even when initialized == -1, before masking.
    const unsigned region = State<unsigned>(NFS_AT(bss_00982D24));
    return initialized == -1 ? 0u : region;
}

unsigned BuildIdentity::HasRegion() {
    return ReadRegion() != 0 ? 1u : 0u;
}
unsigned BuildIdentity::IsNorthAmericaWord() {
    return ReadRegion() == 0 ? 1u : 0u;
}

unsigned BuildIdentity::NorthAmericaReply() {
    const unsigned region = ReadRegion();
    // NEG EAX; SBB AL,AL; INC AL: upper24 belong to the negated word.
    return ((0u - region) & 0xffffff00u) | (region == 0 ? 1u : 0u);
}

unsigned BuildIdentity::EastAsiaReply() {
    const unsigned region = ReadRegion();
    const auto kind = static_cast<BuildRegion>(region);
    const bool selected = kind == BuildRegion::Korea || kind == BuildRegion::Japan ||
        kind == BuildRegion::ChinaTraditional || kind == BuildRegion::China ||
        kind == BuildRegion::Thailand;
    return (region & 0xffffff00u) | (selected ? 1u : 0u);
}

const char* BuildIdentity::RegionName() {
    const auto region = static_cast<BuildRegion>(ReadRegion());
    if (region == BuildRegion::America) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844));
    if (region == BuildRegion::Europe) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A883C));
    if (region == BuildRegion::EuropeEnglish) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8830));
    if (region == BuildRegion::EuropeFrench) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8824));
    if (region == BuildRegion::EuropeGerman) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8818));
    if (region == BuildRegion::EuropeItalian) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A880C));
    if (region == BuildRegion::EuropeSpanish) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8800));
    if (region == BuildRegion::Korea) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87F8));
    if (region == BuildRegion::Japan) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87F0));
    if (region == BuildRegion::Thailand) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87E4));
    if (region == BuildRegion::China) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87DC));
    if (region == BuildRegion::ChinaTraditional) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87C8));
    return reinterpret_cast<const char*>(NFS_AT_INT(unknownBuildRegionText));
}

const char* BuildIdentity::RegionCode() {
    const auto region = static_cast<BuildRegion>(ReadRegion());
    if (region == BuildRegion::America) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x1c));
    if (region == BuildRegion::Europe || region == BuildRegion::EuropeEnglish || region == BuildRegion::EuropeFrench || region == BuildRegion::EuropeGerman ||
        region == BuildRegion::EuropeItalian || region == BuildRegion::EuropeSpanish) {
        return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x18));
    }
    if (region == BuildRegion::Korea) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x14));
    if (region == BuildRegion::Japan) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x10));
    if (region == BuildRegion::Thailand) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0xc));
    if (region == BuildRegion::China) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x8));
    if (region == BuildRegion::ChinaTraditional) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8844, 0x8));
    return reinterpret_cast<const char*>(NFS_AT_INT(unknownBuildRegionText));
}

const char* BuildIdentity::SkuName() {
    return ReadRegion() == 0
               ? reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8908))
               : reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A88FC));
}

const char* BuildIdentity::ProductName() {
    return ReadRegion() == 0
               ? reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8918))
               : reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8910));
}

unsigned char BuildIdentity::BlackEditionFlag() {
    return State<unsigned char>(NFS_AT(data_008F8718));
}

__attribute__((naked, noipa)) static unsigned char BlackEditionFlagEntry() {
    asm volatile("movb %0, %%al\n\tret"
        :: "m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(data_008F8718))) : "eax");
}

__attribute__((naked, noipa)) bool BuildIdentity::ShowLanguageSelection() {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

const char* BuildIdentity::SlusCode() {
    // The original choice tests AL, not the high bytes of EAX.
    const auto alternate = State<unsigned char>(NFS_AT(data_008F8718));
    return alternate != 0
               ? reinterpret_cast<const char*>(NFS_AT(rdata_008A8870))
               : reinterpret_cast<const char*>(NFS_AT(rdata_008A8864));
}

const char* BuildIdentity::OnlineProductName() {
    return reinterpret_cast<const char*>(
        NFS_AT(rdata_008B6890, offsetof(::nfs::copy::Rdata_008B6890, onlineProductName)));
}

const char* BuildIdentity::OnlinePlatformName() {
    return reinterpret_cast<const char*>(
        NFS_AT(rdata_008B68A8, offsetof(::nfs::copy::Rdata_008B68A8, onlinePlatformName)));
}

const char* BuildIdentity::OnlineReleaseYear() {
    return reinterpret_cast<const char*>(
        NFS_AT(rdata_008B68A8, offsetof(::nfs::copy::Rdata_008B68A8, onlineReleaseYear)));
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
char* BuildIdentity::ComposeExecutableName(char* destination) {
    const volatile unsigned anchor = 0;
    char* result;
    // Native retains all five Concat packets until the final ADD60. The first
    // literal is pending before clear+18, and its two buffer words before+1C.
    asm volatile("lea %[anchor], %%eax\n\txor %%eax, %%eax\n\t"
        "mov %%eax, (%%esi)\n\tmov %%eax, 4(%%esi)\n\t"
        "mov %%eax, 8(%%esi)\n\tmov %%eax, 12(%%esi)\n\t"
        "mov %%eax, 16(%%esi)\n\tmov %%eax, 20(%%esi)\n\t"
        "push %[prefix]\n\tmov %%eax, 24(%%esi)\n\t"
        "push %%esi\n\tpush %%esi\n\tmov %%eax, 28(%%esi)\n\tcall %P[concat]\n\t"
        "push %[game]\n\tpush %%esi\n\tpush %%esi\n\tcall %P[concat]\n\t"
        "push %[release]\n\tpush %%esi\n\tpush %%esi\n\tcall %P[concat]\n\t"
        "push %[empty]\n\tpush %%esi\n\tpush %%esi\n\tcall %P[concat]\n\t"
        "push %[extension]\n\tpush %%esi\n\tpush %%esi\n\tcall %P[concat]\n\tadd $60, %%esp"
        : "=&a"(result)
        : "S"(destination), [anchor] "m"(anchor),
          [prefix] "i"(buildLocaleData.executablePrefix),
          [game] "i"(buildLocaleData.gameAbbreviation),
          [release] "i"(buildLocaleData.releaseName),
          [empty] "i"(::nfs::copy::raw::sharedZeroSentinel),
          [extension] "i"(::nfs::copy::raw::rdata_008A887C), [concat] "i"(&str::Concat)
        : "ecx", "edx", "cc", "memory", BUILD_X87);
    return result;
}

__attribute__((naked, noipa))
char* BuildIdentity::WriteVersion(char*, ...) {
    asm volatile("lea 4(%%esp), %%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[format]\n\t"
        "lea 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [format] "i"(&BuildIdentity::FormatVersion) : "memory");
}

__attribute__((naked, noipa))
char* BuildIdentity::WriteVersionWithChangelist(char*) {
    asm volatile("lea 4(%%esp), %%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[format]\n\t"
        "lea 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [format] "i"(&BuildIdentity::FormatVersionWithChangelist) : "memory");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
char* BuildIdentity::FormatVersion(const volatile unsigned* actualDestination) {
    char text[100];
    char* result;
    // Clear all 100 bytes with the native byte/24-word/word/byte pattern.
    // Keep the formatter's 4 words pending while Copy sees a fresh
    // read of the original caller's destination argument, then ADD24.
    asm volatile("lea %[text], %%edi\n\txor %%eax, %%eax\n\tmovb $0, (%%edi)\n\t"
        "inc %%edi\n\tmov $24, %%ecx\n\trep stosl\n\tstosw\n\t"
        "push $3\n\tpush $1\n\tstosb\n\tlea %[text], %%edi\n\t"
        "push %[formatText]\n\tpush %%edi\n\tcall %P[format]\n\t"
        "mov (%%esi), %%edx\n\tpush %%edi\n\tpush %%edx\n\tcall %P[copy]\n\tadd $24, %%esp"
        : "=&a"(result)
        : "S"(actualDestination), [text] "m"(text),
          [formatText] "i"(::nfs::copy::raw::rdata_008A89D0),
          [format] "i"(&str::Format), [copy] "i"(&str::Copy)
        : "ecx", "edx", "edi", "cc", "memory", BUILD_X87);
    return result;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
char* BuildIdentity::FormatVersionWithChangelist(const volatile unsigned* actualDestination) {
    char text[100];
    char* result;
    // Clear the private native-capacity buffer before any formatter call.
    // Keep the formatter's 5 words pending while Copy sees a fresh
    // read of the original caller's destination argument, then ADD28.
    asm volatile("lea %[text], %%edi\n\txor %%eax, %%eax\n\tmovb $0, (%%edi)\n\t"
        "inc %%edi\n\tmov $24, %%ecx\n\trep stosl\n\tstosw\n\t"
        "stosb\n\tmov %c[changelist], %%eax\n\tpush %%eax\n\tlea %[text], %%edi\n\t"
        "push $3\n\tpush $1\n\tpush %[formatText]\n\tpush %%edi\n\tcall %P[format]\n\t"
        "mov (%%esi), %%edx\n\tpush %%edi\n\tpush %%edx\n\tcall %P[copy]\n\tadd $28, %%esp"
        : "=&a"(result)
        : "S"(actualDestination), [text] "m"(text),
          [formatText] "i"(::nfs::copy::raw::rdata_008A89D8),
          [changelist] "i"(::nfs::copy::raw::buildIdentityRecord),
          [format] "i"(&str::Format), [copy] "i"(&str::Copy)
        : "ecx", "edx", "edi", "cc", "memory", BUILD_X87);
    return result;
}
#undef BUILD_X87
}  // namespace nfs::init

NFS_BIND_CODE(0x006cbb40, nfs::init::BuildIdentity::ReadRegion);
NFS_DIAGNOSTIC_CODE(0x006cbb40, nfs::init::BuildIdentity::ReadRegion);
NFS_BIND_CODE(0x00649f00, nfs::init::BuildIdentity::HasRegion);
NFS_DIAGNOSTIC_CODE(0x00649f00, nfs::init::BuildIdentity::HasRegion);
NFS_BIND_CODE(0x00649f10, nfs::init::BuildIdentity::RegionName);
NFS_DIAGNOSTIC_CODE(0x00649f10, nfs::init::BuildIdentity::RegionName);
NFS_BIND_CODE(0x00649fa0, nfs::init::BuildIdentity::RegionCode);
NFS_DIAGNOSTIC_CODE(0x00649fa0, nfs::init::BuildIdentity::RegionCode);
NFS_BIND_CODE(0x0064a010, nfs::init::BuildIdentity::NorthAmericaReply);
NFS_DIAGNOSTIC_CODE(0x0064a010, nfs::init::BuildIdentity::NorthAmericaReply);
NFS_BIND_CODE(0x0064a0c0, nfs::init::BuildIdentity::EastAsiaReply);
NFS_DIAGNOSTIC_CODE(0x0064a0c0, nfs::init::BuildIdentity::EastAsiaReply);
NFS_BIND_CODE(0x0064a170, nfs::init::BuildIdentity::ComposeExecutableName);
NFS_DIAGNOSTIC_CODE(0x0064a170, nfs::init::BuildIdentity::ComposeExecutableName);
NFS_BIND_CODE(0x0064a3a0, nfs::init::BuildIdentity::SkuName);
NFS_DIAGNOSTIC_CODE(0x0064a3a0, nfs::init::BuildIdentity::SkuName);
NFS_BIND_CODE(0x0064a3c0, nfs::init::BuildIdentity::IsNorthAmericaWord);
NFS_DIAGNOSTIC_CODE(0x0064a3c0, nfs::init::BuildIdentity::IsNorthAmericaWord);
NFS_BIND_CODE(0x0064a3d0, nfs::init::BuildIdentity::ProductName);
NFS_DIAGNOSTIC_CODE(0x0064a3d0, nfs::init::BuildIdentity::ProductName);
NFS_BIND_CODE(0x0064bad0, nfs::init::BuildIdentity::WriteVersion);
NFS_DIAGNOSTIC_CODE(0x0064bad0, nfs::init::BuildIdentity::WriteVersion);
NFS_BIND_CODE(0x0064bb20, nfs::init::BuildIdentity::WriteVersionWithChangelist);
NFS_DIAGNOSTIC_CODE(0x0064bb20, nfs::init::BuildIdentity::WriteVersionWithChangelist);
NFS_BIND_CODE(0x0078b610, nfs::init::BuildIdentity::OnlineProductName);
NFS_DIAGNOSTIC_CODE(0x0078b610, nfs::init::BuildIdentity::OnlineProductName);
NFS_BIND_CODE(0x0078b630, nfs::init::BuildIdentity::OnlinePlatformName);
NFS_DIAGNOSTIC_CODE(0x0078b630, nfs::init::BuildIdentity::OnlinePlatformName);
NFS_BIND_CODE(0x0064a150, nfs::init::BuildIdentity::SlusCode);
NFS_DIAGNOSTIC_CODE(0x0064a150, nfs::init::BuildIdentity::SlusCode);

NFS_BIND_CODE(0x0056e2c0, nfs::init::BlackEditionFlagEntry);
NFS_DIAGNOSTIC_CODE(0x0056e2c0, nfs::init::BlackEditionFlagEntry);

NFS_BIND_CODE(0x0064a140, nfs::init::BuildIdentity::ShowLanguageSelection);
NFS_DIAGNOSTIC_CODE(0x0064a140, nfs::init::BuildIdentity::ShowLanguageSelection);
