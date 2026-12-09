#define NFS_COPY_DEFINITIONS
#include "game/memory/original_data/objects.h"
#include "game/string/original_data/objects.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#else
namespace nfs::copy {
struct __attribute__((packed)) Rdata_008941C8 { char field_00[7]; uint8_t unk_07[1]; };
}
#endif
#include "game/memory/formatting/game_format.h"

namespace nfs::copy {
NFS_COPY_RDATA(0x008941BC)
const Rdata_008941BC NFS_COPY_NAME(rdata_008941BC) = {"(badptr)", {}};

NFS_COPY_RDATA(0x008941D0)
const Rdata_008941D0 NFS_COPY_NAME(rdata_008941D0) = "1.#SNAN";

NFS_COPY_RDATA(0x008941D8)
const Rdata_008941D8 NFS_COPY_NAME(rdata_008941D8) = "1.#QNAN";

NFS_COPY_RDATA(0x008941E0)
const Rdata_008941E0 NFS_COPY_NAME(rdata_008941E0) = "1.#INF ";

NFS_COPY_RDATA(0x008941E8)
const Rdata_008941E8 NFS_COPY_NAME(rdata_008941E8) = "-1.#INF";

NFS_COPY_RDATA(0x008941C8)
const Rdata_008941C8 NFS_COPY_NAME(rdata_008941C8) = {"(null)", {}};

NFS_COPY_REF(rdata_008941BC);
NFS_COPY_REF(rdata_008941C8);
NFS_COPY_REF(rdata_008941D0);
NFS_COPY_REF(rdata_008941D8);
NFS_COPY_REF(rdata_008941E0);
NFS_COPY_REF(rdata_008941E8);

NFS_COPY_DATA(0x008ED38C)
NfsPtr NFS_COPY_NAME(data_008ED38C) = rdata_008941E8_ref;

NFS_COPY_DATA(0x008ED390)
NfsPtr NFS_COPY_NAME(data_008ED390) = rdata_008941E0_ref;

NFS_COPY_DATA(0x008ED394)
Data_008ED394 NFS_COPY_NAME(data_008ED394) = {
    rdata_008941D8_ref, rdata_008941D0_ref
};

NFS_COPY_DATA(0x008ED39C)
NfsPtr NFS_COPY_NAME(data_008ED39C) = rdata_008941C8_ref;

NFS_COPY_DATA(0x008ED3A0)
NfsPtr NFS_COPY_NAME(data_008ED3A0) = rdata_008941BC_ref;

NFS_COPY_DATA(0x008ED3A4)
Group_008ED3A4 NFS_COPY_NAME(group_008ED3A4) = {0x2e, {0x032c, 0x00}};
NFS_COPY_ALIAS(data_008ED3A4, group_008ED3A4, 0);
NFS_COPY_ALIAS(data_008ED3A5, group_008ED3A4, 1);

} // namespace nfs::copy

namespace nfs::memory {
GameFormatEnvironment GameFormattingEnvironment(bool (*readable)(const void*), GameFormatConsole* console) {
    const auto cell = [](const NfsPtr& pointer) -> const char* const& {
        return reinterpret_cast<const char* const&>(pointer);
    };
    auto& locale = nfs::copy::group_008ED3A4;
    const auto* bytes = reinterpret_cast<const unsigned char*>(&locale);
    return {cell(nfs::copy::data_008ED38C), cell(nfs::copy::data_008ED390),
            cell(nfs::copy::data_008ED394[0]), cell(nfs::copy::data_008ED39C),
            cell(nfs::copy::data_008ED3A0), bytes[0], bytes[1],
            reinterpret_cast<const signed char&>(bytes[2]), readable, console};
}
GameFormatStatistics& GameFormattingStatistics() {
    static GameFormatStatistics statistics{};
    return statistics;
}
} // namespace nfs::memory
