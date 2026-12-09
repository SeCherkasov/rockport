#include "game/frontend/garage/carcustomizemanager.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashFormatted(const char*, ...);
}
namespace nfs::frontend {
bool HasString_56bc00(unsigned);
namespace {
const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

const char* CaptionCategory(CarCustomizeManager* manager, int part) {
    switch (part) {
    case 0x101: return Text(NFS_AT(rdata_008B7C68));
    case 0x102: return Text(NFS_AT(rdata_008B7C8C));
    case 0x104: return Text(NFS_AT(rdata_008B7C5C));
    case 0x105: return Text(NFS_AT(rdata_008B7C3C));
    case 0x201: return Text(NFS_AT(rdata_008B7C50));
    case 0x202: return Text(NFS_AT(rdata_008B7C28));
    case 0x203: return Text(NFS_AT(rdata_008B7C18));
    case 0x204: return Text(NFS_AT(rdata_008B7C08));
    case 0x205: return Text(NFS_AT(rdata_008B7BFC));
    case 0x206: return Text(NFS_AT(rdata_008B7BF0));
    case 0x207: {
        using HasTurbo = unsigned char NFS_THISCALL(void*);
        return CodeAt<HasTurbo>(0x007afae0u)(manager) != 0
            ? Text(NFS_AT(rdata_008B7BE4)) : Text(NFS_AT(rdata_008B7BD0));
    }
    case 0x301: return Text(NFS_AT(rdata_008B7BC0));
    case 0x303: return Text(NFS_AT(rdata_008B7BB0));
    case 0x304: return Text(NFS_AT(rdata_008B7B9C));
    case 0x306: return Text(NFS_AT(rdata_008B7B8C));
    case 0x307: return Text(NFS_AT(rdata_008B7B80));
    default:
        if (part >= 0x402 && part <= 0x409) return Text(NFS_AT(rdata_008B7B70));
        if ((part >= 0x501 && part <= 0x506) || (part >= 0x601 && part <= 0x606))
            return Text(NFS_AT(rdata_008B7B60));
        if (part >= 0x701 && part <= 0x70B) return Text(NFS_AT(rdata_008B7B54));
        return nullptr;
    }
}
}  // namespace

unsigned CarCustomizeManager::PartCaptionHash(int part, const int& indexArgument) {
    constexpr unsigned missing = 0x9bb9ccc3u;
    const char* category = CaptionCategory(this, part);
    if (category == nullptr) return missing;
    // Native loads the caller's index only after the turbo provider returns.
    const int index = static_cast<const volatile int&>(indexArgument);
    if (index == 0) return missing;
    char buffer[0x64];
    str::FormatIgnoringSize(buffer, sizeof(buffer), Text(NFS_AT(rdata_008B7C78)), category, index);
    const unsigned key = str::HashFormatted(buffer);
    using HasCaption = bool(unsigned);
    // Keep the native AL==1 comparison while using the provider's declared type.
    const unsigned char answer = ::nfs::Opaque(static_cast<unsigned char>(
        Named<HasCaption>(&HasString_56bc00)(key)));
    return answer == 1 ? key : missing;
}
}  // namespace nfs::frontend
