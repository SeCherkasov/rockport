#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/car/render/car_render_record_catalog.h"
#include "core/field.h"
#include "game/car/parts/carpart.h"
#include "game/car/parts/carparttable.h"
#include "game/car/parts/ride_part_catalogue.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

constexpr std::uint32_t kRidePartCatalogueBytes = 0xda8u;
constexpr std::uint32_t kNoRidePartKind = 0xffffffffu;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// Both stock slot readers use a scaled DWORD address. Keep every byte of
// the catalogue, including the exclusions and trailing words, at its local
// offset so wrapped indices within the catalogue see the same values.
struct RidePartCatalogue {
    std::uint32_t slotKindsAndPadding[0x8c];
    RidePartExclusion exclusions[kRidePartExclusionCount];
    std::uint32_t trailingWords[74];
};

static_assert(offsetof(RidePartCatalogue, slotKindsAndPadding) == 0);
static_assert(offsetof(RidePartCatalogue, exclusions) == 0x230);
static_assert(offsetof(RidePartCatalogue, trailingWords) == 0xc80);
static_assert(sizeof(RidePartCatalogue) == kRidePartCatalogueBytes);

constinit RidePartCatalogue ridePartCatalogue{
    {
        0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u,
        0x00000005u, 0x00000006u, 0x00000007u, 0x00000008u, 0x00000009u,
        0x0000000au, 0x0000000bu, 0x0000000cu, 0x0000000du, 0x0000000eu,
        0x0000000fu, 0x00000010u, 0x00000011u, 0x00000012u, 0x00000013u,
        0x00000014u, 0x00000015u, 0x00000016u, 0x00000017u, 0x00000018u,
        0x00000019u, 0x0000001au, 0x0000001bu, 0x0000001cu, 0x0000001du,
        0x0000001eu, 0x0000001fu, 0x00000020u, 0x00000021u, 0x00000022u,
        0x00000023u, 0x00000024u, 0x00000025u, 0x00000026u, 0x00000027u,
        0x00000028u, 0x00000029u, 0x0000002au, 0x0000002bu, 0x0000002cu,
        0x0000002du, 0x0000002eu, 0x0000002fu, 0x00000030u, 0x00000031u,
        0x00000032u, 0x00000033u, 0x00000034u, 0x00000035u, 0x00000036u,
        0x00000037u, 0x00000038u, 0x00000039u, 0x0000003au, 0x0000003bu,
        0x0000003cu, 0x0000003du, 0x0000003eu, 0x0000003fu, 0x00000040u,
        0x00000041u, 0x00000043u, 0x00000043u, 0x00000044u, 0x00000045u,
        0x00000046u, 0x00000047u, 0x00000048u, 0x00000049u, 0x0000004au,
        0x0000004bu, 0x0000004cu, 0x0000004fu, 0x0000004eu, 0x0000004du,
        0x0000004du, 0x0000004du, 0x0000004du, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u, 0x00000050u,
        0x00000050u, 0x00000051u, 0x00000052u, 0x00000053u, 0x00000053u,
        0x00000053u, 0x00000054u, 0x00000055u, 0x00000056u, 0x00000000u,
    },
    {
        {0, 23, 0xe8d2e5ffu}, {1, 23, 0xe956a4f1u}, {1, 23, 0xe956a4f2u},
        {1, 23, 0xe956a4f3u}, {2, 23, 0x8f168b7eu}, {2, 44, 0xd9abd542u},
        {5, 44, 0xc784955eu}, {9, 23, 0x2bd81027u}, {9, 23, 0x2bd81028u},
        {9, 23, 0x2bd81029u}, {9, 23, 0x2bd8102au}, {9, 23, 0x2bd8102bu},
        {9, 44, 0x3b1ad10fu}, {9, 63, 0x991cee62u}, {9, 63, 0x7f1053d1u},
        {9, 63, 0x81657c72u}, {9, 63, 0xc50b16afu}, {9, 63, 0xcc0a9092u},
        {9, 63, 0xce5fb933u}, {9, 63, 0x0b05d98du}, {9, 63, 0x75bbb14du},
        {9, 63, 0x7810d9eeu}, {9, 63, 0x7a66028fu}, {9, 63, 0x12055370u},
        {9, 63, 0x1904cd53u}, {9, 63, 0x5caa6790u}, {9, 63, 0x1307ab39u},
        {9, 63, 0x87841c3au}, {9, 63, 0xb99ce957u}, {9, 63, 0x17123c5au},
        {9, 63, 0x8b8ead5bu}, {9, 63, 0x60322775u}, {9, 63, 0x7cbb2b30u},
        {9, 63, 0x860fcdb4u}, {9, 63, 0xbe0b9cccu}, {9, 63, 0x0d5b022eu},
        {9, 63, 0x5a553eefu}, {9, 63, 0x4115e735u}, {9, 63, 0xb5925836u},
        {9, 63, 0x2a0ec937u}, {9, 63, 0xbda77a78u}, {9, 63, 0x1b1ccd7bu},
        {9, 63, 0x4d359a98u}, {9, 63, 0x9e8b3a38u}, {9, 63, 0x707cfe3cu},
        {9, 63, 0xd4ae9876u}, {9, 63, 0x5c279654u}, {9, 63, 0xd8b92997u},
        {12, 23, 0xb2c9e987u}, {12, 23, 0xb2c9e988u}, {12, 23, 0xb2c9e989u},
        {12, 44, 0xf105f72du}, {15, 23, 0xaba9eec4u}, {15, 44, 0xb58a8e48u},
        {21, 44, 0x1807efb0u}, {22, 23, 0x8e197287u}, {22, 23, 0x8e197288u},
        {22, 23, 0x8e197289u}, {22, 23, 0x8e19728au}, {22, 23, 0x8e19728bu},
        {22, 44, 0x74304f6fu}, {22, 63, 0xfb5e50c2u}, {22, 63, 0x7733ce31u},
        {22, 63, 0x7988f6d2u}, {22, 63, 0xbd2e910fu}, {22, 63, 0xc42e0af2u},
        {22, 63, 0xc6833393u}, {22, 63, 0x032953edu}, {22, 63, 0x6ddf2badu},
        {22, 63, 0x7034544eu}, {22, 63, 0x72897cefu}, {22, 63, 0x0a28cdd0u},
        {22, 63, 0x112847b3u}, {22, 63, 0x54cde1f0u}, {22, 63, 0x7f658999u},
        {22, 63, 0xf3e1fa9au}, {22, 63, 0x25fac7b7u}, {22, 63, 0x83701abau},
        {22, 63, 0xf7ec8bbbu}, {22, 63, 0xcc9005d5u}, {22, 63, 0x74dea590u},
        {22, 63, 0x7e334814u}, {22, 63, 0xb62f172cu}, {22, 63, 0x057e7c8eu},
        {22, 63, 0x5278b94fu}, {22, 63, 0xad73c595u}, {22, 63, 0x21f03696u},
        {22, 63, 0x966ca797u}, {22, 63, 0x2a0558d8u}, {22, 63, 0x877aabdbu},
        {22, 63, 0xb99378f8u}, {22, 63, 0x0ae91898u}, {22, 63, 0xdcdadc9cu},
        {22, 63, 0x410c76d6u}, {22, 63, 0xc88574b4u}, {22, 63, 0x451707f7u},
        {23, 44, 0xa03cc930u}, {40, 23, 0x46e0b5bcu}, {40, 23, 0x46e0b5bdu},
        {40, 23, 0x46e0b5beu}, {40, 23, 0x46e0b5bfu}, {40, 23, 0x46e0b5c0u},
        {40, 44, 0x903256c4u}, {40, 63, 0xb42593f7u}, {40, 63, 0x7ed8b2a6u},
        {40, 63, 0x812ddb47u}, {40, 63, 0xc4d37584u}, {40, 63, 0xcbd2ef67u},
        {40, 63, 0xce281808u}, {40, 63, 0x0ace3862u}, {40, 63, 0x75841022u},
        {40, 63, 0x77d938c3u}, {40, 63, 0x7a2e6164u}, {40, 63, 0x11cdb245u},
        {40, 63, 0x18cd2c28u}, {40, 63, 0x5c72c665u}, {40, 63, 0x91d015eeu},
        {40, 63, 0x064c86efu}, {40, 63, 0x3865540cu}, {40, 63, 0x95daa70fu},
        {40, 63, 0x0a571810u}, {40, 63, 0xdefa922au}, {40, 63, 0x7c838a05u},
        {40, 63, 0x85d82c89u}, {40, 63, 0xbdd3fba1u}, {40, 63, 0x0d236103u},
        {40, 63, 0x5a1d9dc4u}, {40, 63, 0xbfde51eau}, {40, 63, 0x345ac2ebu},
        {40, 63, 0xa8d733ecu}, {40, 63, 0x3c6fe52du}, {40, 63, 0x99e53830u},
        {40, 63, 0xcbfe054du}, {40, 63, 0x1d53a4edu}, {40, 63, 0xef4568f1u},
        {40, 63, 0x5377032bu}, {40, 63, 0xdaf00109u}, {40, 63, 0x5781944cu},
        {41, 23, 0x804da256u}, {41, 23, 0x804da257u}, {41, 23, 0x804da258u},
        {41, 23, 0x804da259u}, {41, 23, 0x804da25au}, {41, 44, 0x6452f99eu},
        {41, 63, 0xed928091u}, {41, 63, 0xc7332dc0u}, {41, 63, 0xc9885661u},
        {41, 63, 0x0d2df09eu}, {41, 63, 0x142d6a81u}, {41, 63, 0x16829322u},
        {41, 63, 0x5328b37cu}, {41, 63, 0xbdde8b3cu}, {41, 63, 0xc033b3ddu},
        {41, 63, 0xc288dc7eu}, {41, 63, 0x5a282d5fu}, {41, 63, 0x6127a742u},
        {41, 63, 0xa4cd417fu}, {41, 63, 0x776af2c8u}, {41, 63, 0xebe763c9u},
        {41, 63, 0x1e0030e6u}, {41, 63, 0x7b7583e9u}, {41, 63, 0xeff1f4eau},
        {41, 63, 0xc4956f04u}, {41, 63, 0xc4de051fu}, {41, 63, 0xce32a7a3u},
        {41, 63, 0x062e76bbu}, {41, 63, 0x557ddc1du}, {41, 63, 0xa27818deu},
        {41, 63, 0xa5792ec4u}, {41, 63, 0x19f59fc5u}, {41, 63, 0x8e7210c6u},
        {41, 63, 0x220ac207u}, {41, 63, 0x7f80150au}, {41, 63, 0xb198e227u},
        {41, 63, 0x02ee81c7u}, {41, 63, 0xd4e045cbu}, {41, 63, 0x3911e005u},
        {41, 63, 0xc08adde3u}, {41, 63, 0x3d1c7126u}, {47, 23, 0x97c932e7u},
        {47, 44, 0xd2748d4bu}, {49, 23, 0x3d86ce7eu}, {49, 23, 0x3d86ce7fu},
        {49, 23, 0x3d86ce80u}, {49, 23, 0x3d86ce81u}, {49, 23, 0x3d86ce82u},
        {49, 44, 0x80f756c6u}, {49, 63, 0xaacbacb9u}, {49, 63, 0xb76803e8u},
        {49, 63, 0xb9bd2c89u}, {49, 63, 0xfd62c6c6u}, {49, 63, 0x046240a9u},
        {49, 63, 0x06b7694au}, {49, 63, 0x435d89a4u}, {49, 63, 0xae136164u},
        {49, 63, 0xb0688a05u}, {49, 63, 0xb2bdb2a6u}, {49, 63, 0x4a5d0387u},
        {49, 63, 0x515c7d6au}, {49, 63, 0x950217a7u}, {49, 63, 0x608df7f0u},
        {49, 63, 0xd50a68f1u}, {49, 63, 0x0723360eu}, {49, 63, 0x64988911u},
        {49, 63, 0xd914fa12u}, {49, 63, 0xadb8742cu}, {49, 63, 0xb512db47u},
        {49, 63, 0xbe677dcbu}, {49, 63, 0xf6634ce3u}, {49, 63, 0x45b2b245u},
        {49, 63, 0x92acef06u}, {49, 63, 0x8e9c33ecu}, {49, 63, 0x0318a4edu},
        {49, 63, 0x779515eeu}, {49, 63, 0x0b2dc72fu}, {49, 63, 0x68a31a32u},
        {49, 63, 0x9abbe74fu}, {49, 63, 0xec1186efu}, {49, 63, 0xbe034af3u},
        {49, 63, 0x2234e52du}, {49, 63, 0xa9ade30bu}, {49, 63, 0x263f764eu},
        {50, 44, 0xcfef89ceu}, {52, 23, 0xfd1f047cu}, {52, 23, 0xfd1f047du},
        {52, 23, 0xfd1f047eu}, {55, 23, 0x3ad7b64bu}, {55, 23, 0x3ad7b64cu},
        {55, 23, 0x3ad7b64du}, {55, 23, 0x3ad7b64eu}, {55, 23, 0x3ad7b64fu},
        {55, 44, 0x3cdb89b3u}, {55, 63, 0xa81c9486u}, {55, 63, 0x4c9212f5u},
        {55, 63, 0x4ee73b96u}, {55, 63, 0x928cd5d3u}, {55, 63, 0x998c4fb6u},
        {55, 63, 0x9be17857u}, {55, 63, 0xd88798b1u}, {55, 63, 0x433d7071u},
        {55, 63, 0x45929912u}, {55, 63, 0x47e7c1b3u}, {55, 63, 0xdf871294u},
        {55, 63, 0xe6868c77u}, {55, 63, 0x2a2c26b4u}, {55, 63, 0xe5b8c7ddu},
        {55, 63, 0x5a3538deu}, {55, 63, 0x8c4e05fbu}, {55, 63, 0xe9c358feu},
        {55, 63, 0x5e3fc9ffu}, {55, 63, 0x32e34419u}, {55, 63, 0x4a3cea54u},
        {55, 63, 0x53918cd8u}, {55, 63, 0x8b8d5bf0u}, {55, 63, 0xdadcc152u},
        {55, 63, 0x27d6fe13u}, {55, 63, 0x13c703d9u}, {55, 63, 0x884374dau},
        {55, 63, 0xfcbfe5dbu}, {55, 63, 0x9058971cu}, {55, 63, 0xedcdea1fu},
        {55, 63, 0x1fe6b73cu}, {55, 63, 0x713c56dcu}, {55, 63, 0x432e1ae0u},
        {55, 63, 0xa75fb51au}, {55, 63, 0x2ed8b2f8u}, {55, 63, 0xab6a463bu},
        {58, 23, 0x6267cefbu}, {58, 23, 0x6267cefcu}, {58, 23, 0x6267cefdu},
        {58, 23, 0x6267cefeu}, {58, 23, 0x6267ceffu}, {58, 44, 0xda42e063u},
        {58, 63, 0x988b17a5u}, {58, 63, 0x9ae04046u}, {58, 63, 0xde85da83u},
        {58, 63, 0xe5855466u}, {58, 63, 0xe7da7d07u}, {58, 63, 0x24809d61u},
        {58, 63, 0x8f367521u}, {58, 63, 0x918b9dc2u}, {58, 63, 0x93e0c663u},
        {58, 63, 0x2b801744u}, {58, 63, 0x327f9127u}, {58, 63, 0x76252b64u},
        {58, 63, 0xdda3ce8du}, {58, 63, 0x52203f8eu}, {58, 63, 0x84390cabu},
        {58, 63, 0xe1ae5faeu}, {58, 63, 0x562ad0afu}, {58, 63, 0x2ace4ac9u},
        {58, 63, 0x9635ef04u}, {58, 63, 0x9f8a9188u}, {58, 63, 0xd78660a0u},
        {58, 63, 0x26d5c602u}, {58, 63, 0x73d002c3u}, {58, 63, 0x0bb20a89u},
        {58, 63, 0x802e7b8au}, {58, 63, 0xf4aaec8bu}, {58, 63, 0x88439dccu},
        {58, 63, 0xe5b8f0cfu}, {58, 63, 0x17d1bdecu}, {58, 63, 0x69275d8cu},
        {58, 63, 0x3b192190u}, {58, 63, 0x9f4abbcau}, {58, 63, 0x26c3b9a8u},
        {58, 63, 0xa3554cebu}, {59, 23, 0x5c7e635eu}, {59, 23, 0x5c7e635fu},
        {59, 23, 0x5c7e6360u}, {59, 44, 0x74d5e864u}, {60, 44, 0x8c8460b1u},
        {62, 23, 0xae31399cu}, {65, 23, 0xaab1f8e2u}, {65, 44, 0x300b9d26u},
        {66, 44, 0x9806a3fbu}, {67, 23, 0x6ea1c69eu}, {69, 23, 0x544edd9au},
        {69, 23, 0x544edd9bu}, {69, 23, 0x544edd9cu}, {69, 23, 0x544edd9du},
        {69, 23, 0x544edd9eu}, {69, 44, 0x14d85b62u}, {69, 63, 0x7e0a5dc3u},
        {69, 63, 0x7bb53522u}, {69, 63, 0x6d35c7ebu}, {69, 63, 0xf8b956eau},
        {70, 44, 0x932dc043u}, {74, 23, 0x8a67d06eu}, {74, 44, 0x1d49c032u},
    },
    {
        0x0000003fu, 0xffffffffu,
        0x0000283cu, 0x000a4614u, 0x0a461400u, 0x50140000u, 0x0000003eu,
        0xffffffffu, 0x0000283cu, 0x000a4614u, 0x0a461400u, 0x50140000u,
        0x0000002cu, 0xffffffffu, 0x0000283cu, 0x000a4614u, 0x0a461400u,
        0x50140000u, 0x00000042u, 0xffffffffu, 0x0000283cu, 0x000a4614u,
        0x0a461400u, 0x50140000u, 0x00000083u, 0xffffffffu, 0x00003232u,
        0x000a4614u, 0x0a461400u, 0x50140000u, 0x00000041u, 0xffffffffu,
        0x00003232u, 0x000a4614u, 0x0a461400u, 0x50140000u, 0x00000040u,
        0xffffffffu, 0x00003232u, 0x000a4614u, 0x0a461400u, 0x50140000u,
        0x0000004du, 0xffffffffu, 0x00001450u, 0x000a1e3cu, 0x0a0a1e32u,
        0x14141428u, 0x00000053u, 0xffffffffu, 0x00001e46u, 0x000a3228u,
        0x0a1e2814u, 0x1e1e1e0au, 0x0000005bu, 0xffffffffu, 0x00001e46u,
        0x000a3228u, 0x0a1e2814u, 0x1e1e1e0au, 0x0000004cu, 0xffffffffu,
        0x00001e46u, 0x00003232u, 0x00142828u, 0x00281e1eu, 0x0000004eu,
        0xffffffffu, 0x00001e46u, 0x00003232u, 0x00142828u, 0x00281e1eu,
        0x0000000cu, 0u
    },
};
#endif

using SlotLookupWord = std::uint32_t __attribute__((may_alias));

constexpr std::uint32_t RidePartSlotByteOffset(std::uint32_t slot) {
    return slot * 4u;
}

constexpr bool HasRidePartSlotWord(std::uint32_t offset) {
    return offset < kRidePartCatalogueBytes;
}

std::uint32_t ReadRidePartSlotAtOffset(std::uint32_t offset) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto base = reinterpret_cast<std::uint32_t>(&ridePartCatalogue);
#else
    const std::uint32_t base = 0x009036a0u;
#endif
    return *reinterpret_cast<const volatile SlotLookupWord*>(Opaque(base) + offset);
}
}  // namespace

std::uint32_t ReadRidePartSlotKind(std::uint32_t slot) {
    const std::uint32_t offset = RidePartSlotByteOffset(slot);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if (!HasRidePartSlotWord(offset)) return kNoRidePartKind;
#endif
    return ReadRidePartSlotAtOffset(offset);
}

std::span<const RidePartExclusion, kRidePartExclusionCount> RandomRidePartExclusions() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return ridePartCatalogue.exclusions;
#else
    using Exclusions = RidePartExclusion[kRidePartExclusionCount];
    return *reinterpret_cast<const Exclusions*>(0x009038d0u);
#endif
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00739680, nfs::car::ReadRidePartSlotKind);
NFS_DIAGNOSTIC_CODE(0x00739680, nfs::car::ReadRidePartSlotKind);

// CarPartDatabase, zWorld.obj.

// 0x00747C40 -- look a part record up in the catalogue at 0x009B26A8.
// thiscall, `ret 0x14`: the catalogue in ecx and five stack words -- the car
// model, the slot, a name key (zero means "any"), the record the previous
// answer left off at (null means "from the start"), and a variant that is -1
// at all but one site. It answers the fourteen-byte record or nothing.
//
// 0x007399F0 is asked first, for the pair of keys that name the slot: it
// answers a pointer to two words (0x009AF270, or a row of the table at
// 0x009B09F0), and the pair is a preferred key and a fallback. When the caller
// handed a record back, the pass the record belongs to is found by matching
// its own key against the pair, and the walk resumes inside that pass; a
// caller that handed nothing starts at pass zero. Two passes at most: the
// bound is the literal `cmp edx,0x2` at 0x00747C8A, 0x00747CA7 and 0x00747DD4.
//
// Each pass walks the catalogue's circular list of tables -- the head is the
// catalogue itself and each node carries a base at +0x34 and a count at +0x38,
// fourteen bytes to a record. Inside a table the starting record is either the
// one after the caller's, or whatever the binary search at 0x004FB330 finds
// for the key's index. That index is the position of the pass key in the name
// table at 0x009B09C4 (count at 0x009B09C8), or 0xFF when it is not there --
// and only the LOW BYTE of that argument is ever read (`mov dl,[esp+0x14]` at
// 0x004FB360), which is why the original writes it with `mov BYTE PTR` into a
// word-sized slot and leaves the other three bytes as they were.
//
// A record answers when its kind byte at +0x4 equals the word the table at
// 0x009036A0 holds for the slot, its name at +0x7 resolves to the pass key,
// its packed identifier -- the two halves at +0x0 and +0x2, high half second
// -- equals the key when a key was asked for, and the three top bits of +0x5
// equal the variant, or the variant is -1.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

// 0x007399F0 -- cdecl, two arguments, bare `ret`; the slot first, the model
// second (the model is what it multiplies by 0xD0).
// 0x004FB330 -- cdecl, five arguments, bare `ret`: the key byte, the base, the
// count, the byte offset the key sits at, and the stride.
using SearchFn = unsigned char*(int key, unsigned char* base, int count,
                                int keyOffset, int stride);

}  // namespace

// 0x00747C40, 450 bytes. thiscall, `ret 0x14`.
void* NFS_THISCALL CarPartDatabase_NewGetCarPart(void* self, int model, int slot,
                                     unsigned key, void* cursor, int variant) {
    auto* const database = static_cast<::nfs::copy::Bss_009B26A8*>(self);
    const auto slotOffset = ::nfs::car::RidePartSlotByteOffset(static_cast<std::uint32_t>(slot));
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // An address outside the catalogue names no slot. Reject it before the
    // separate slot-type lookup can also index its loaded resource table.
    if (!::nfs::car::HasRidePartSlotWord(slotOffset)) return nullptr;
#endif
    unsigned* const pair = ::nfs::car::CarRenderRecordCatalog::ResolveSlotTypes(slot, model);
    const int expected = __builtin_bit_cast(int, ::nfs::car::ReadRidePartSlotAtOffset(slotOffset));

    int matched = 0;
    if (cursor != nullptr) {
        const unsigned* const names = reinterpret_cast<const unsigned*>(::nfs::world::VehiclePartRegistry().typeHashes);
        const unsigned want = names[static_cast<::nfs::car::CarPart*>(cursor)->field_7];
        while (matched < 2 && want != pair[matched]) {
            ++matched;
        }
        if (matched == 2) {
            return nullptr;
        }
    }
    if (matched >= 2) {
        return nullptr;
    }

    for (int index = matched; index < 2; ++index) {
        const unsigned* const passKey = pair + index;
        if (*passKey == 0) {
            continue;
        }
        unsigned char* node = static_cast<unsigned char*>(database->next);
        if (node == static_cast<unsigned char*>(self)) {
            continue;
        }
        do {
            {
                auto* const table = reinterpret_cast<::nfs::car::CarPartTablePrefix*>(node);
                const unsigned count_bits = table->part_count;
                const int count = static_cast<int>(count_bits);
                unsigned char* const base = static_cast<unsigned char*>(table->parts);
                unsigned char* const end = ::nfs::car::CarPartAddress(base, count_bits * 0xeu);
                unsigned char* record = nullptr;

                if (cursor != nullptr && index == matched) {
                    unsigned char* const from =
                        static_cast<unsigned char*>(cursor);
                    if (reinterpret_cast<unsigned>(from) < reinterpret_cast<unsigned>(base) ||
                        reinterpret_cast<unsigned>(from) >= reinterpret_cast<unsigned>(end)) {
                        goto next_node;
                    }
                    record = ::nfs::car::CarPartAddress(from, 0xeu);
                } else {
                    // Only the low byte of this reaches 0x004FB330.
                    unsigned char kind = 0xff;
                    const unsigned known = static_cast<unsigned>(::nfs::world::VehiclePartRegistry().typeCount);
                    for (unsigned n = 0; n < known; ++n) {
                        const unsigned* const names =
                            reinterpret_cast<const unsigned*>(::nfs::world::VehiclePartRegistry().typeHashes);
                        if (names[n] == *passKey) {
                            kind = static_cast<unsigned char>(n);
                            break;
                        }
                    }
                    record = ::nfs::CodeAt<SearchFn>(0x004fb330u)(kind, base,
                                                                  count, 7, 0xe);
                    if (record == nullptr) {
                        goto next_node;
                    }
                }

                while (reinterpret_cast<unsigned>(record) < reinterpret_cast<unsigned>(end)) {
                    auto* const part = reinterpret_cast<::nfs::car::CarPart*>(record);
                    if (part->field_4 == expected) {
                        const unsigned* const names =
                            reinterpret_cast<const unsigned*>(::nfs::world::VehiclePartRegistry().typeHashes);
                        if (names[part->field_7] == *passKey) {
                            bool wanted = true;
                            if (key != 0) {
                                const volatile auto* const identifier =
                                    reinterpret_cast<const volatile ::nfs::car::CarPart*>(record);
                                const unsigned high = identifier->field_2;
                                const unsigned low = identifier->field_0;
                                const unsigned packed = (high << 16) | low;
                                wanted = (packed == key);
                            }
                            if (wanted) {
                                const int kind = part->field_5 >> 5;
                                if (kind == variant || variant == -1) {
                                    return record;
                                }
                            }
                        }
                    }
                    record = ::nfs::car::CarPartAddress(record, 0xeu);
                }
            }
        next_node:
            node = static_cast<unsigned char*>(
                reinterpret_cast<::nfs::car::CarPartTablePrefix*>(node)->next);
        } while (node != static_cast<unsigned char*>(self));
    }

    return nullptr;
}

}  // namespace nfs::frontend

namespace nfs::world {
// 0x00747E30, 33 bytes. The five words are handed to 0x00747C40 (thiscall,
// `ret 0x14`) on the same database, reordered: the previous part (first
// word here, pushed fourth at 0x00747E3D) becomes its fourth word, the
// others keep their order. The callers 0x007AF5DE and 0x007BEB2A push
// (-1, 0, slot, model, previous) with ecx 0x009B26A8 and read eax.
// thiscall, `ret 0x14`.
using NextPart747e30Fn = void* NFS_THISCALL(void* self, int model, int slot,
                                            unsigned key, void* previous,
                                            int variant);

// 0x00747E10, 30 bytes. The same lookup with no previous part: the four
// words go on in order with a zero pushed as the fourth (0x00747E1D).
// thiscall, `ret 0x10`.
void* NFS_THISCALL FirstPart_747e10(void* self, int model, int slot,
                                    unsigned key, int variant) {
    return ::nfs::Named<NextPart747e30Fn>(&::nfs::frontend::CarPartDatabase_NewGetCarPart)(self, model, slot, key,
                                                 nullptr, variant);
}

}  // namespace nfs::world

namespace nfs::world {
void* NFS_THISCALL NextPart_747e30(void* self, void* previous, int model,
                                   int slot, unsigned key, int variant) {
    return ::nfs::Named<NextPart747e30Fn>(&::nfs::frontend::CarPartDatabase_NewGetCarPart)(self, model, slot, key,
                                                 previous, variant);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00747c40, nfs::frontend::CarPartDatabase_NewGetCarPart);
NFS_DIAGNOSTIC_CODE(0x00747c40, nfs::frontend::CarPartDatabase_NewGetCarPart);
NFS_BIND_CODE(0x00747e10, nfs::world::FirstPart_747e10);
NFS_DIAGNOSTIC_CODE(0x00747e10, nfs::world::FirstPart_747e10);
NFS_BIND_CODE(0x00747e30, nfs::world::NextPart_747e30);
NFS_DIAGNOSTIC_CODE(0x00747e30, nfs::world::NextPart_747e30);
