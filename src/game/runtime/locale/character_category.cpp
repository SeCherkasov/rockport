#include "game/runtime/locale/category_value.h"
#include "platform/imports.h"
#include "game/runtime/locale/character_category.h"
#include "game/runtime/locale/locale_category_identity.h"
#include "game/runtime/locale/text_classification.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/byte_memory.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
struct __attribute__((may_alias)) CodePageInformation {
    unsigned maxCharacterBytes;
    unsigned char defaultCharacter[2];
    unsigned char leadRanges[12];
    unsigned char padding[2];
};
static_assert(sizeof(CodePageInformation) == 0x14);
static_assert(offsetof(CodePageInformation, leadRanges) == 6);
namespace {
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned& CodePageStorage() {
    return *reinterpret_cast<unsigned*>(NFS_AT(bss_009BADB0));
}
unsigned CodePage() { return Cell<unsigned>(NFS_AT(bss_009BADB0)); }
void PublishDefault() {
    Cell<unsigned short*>(NFS_AT(data_00907294)) =
        reinterpret_cast<unsigned short*>(NFS_AT(rdata_008BD9E0));
    Cell<int*>(NFS_AT(bss_009C5090)) = nullptr;
    Cell<unsigned short*>(NFS_AT(bss_009C508C)) = nullptr;
}
void ReleasePartial(int* references, CharacterClassTable* table, char* sample) {
    memory::runtime::Release(references);
    memory::runtime::Release(table);
    memory::runtime::Release(sample);
}
void FillSample(char* sample) {
    for (unsigned code = 0; code != 256; ++code)
        reinterpret_cast<volatile unsigned char*>(sample)[code] =
            static_cast<unsigned char>(code);
}
void ClearLeadSamples(char* sample, const volatile CodePageInformation& info) {
    // Range bounds remain fresh after every sample write; imported storage can
    // alias any byte of the sample. The list terminates at either zero bound.
    for (unsigned pair = 0;; pair += 2) {
        const volatile unsigned char* range =
            reinterpret_cast<const volatile unsigned char*>(
                reinterpret_cast<unsigned>(&info) +
                offsetof(CodePageInformation, leadRanges) + pair);
        if (range[0] == 0 || range[1] == 0) return;
        int code = range[0];
        while (code <= range[1]) {
            reinterpret_cast<volatile unsigned char*>(sample)[code] = 0;
            ++code;
        }
    }
}
void MarkLeadClasses(CharacterClassTable* table,
                     const volatile CodePageInformation& info) {
    for (unsigned pair = 0;; pair += 2) {
        const volatile unsigned char* range =
            reinterpret_cast<const volatile unsigned char*>(
                reinterpret_cast<unsigned>(&info) +
                offsetof(CodePageInformation, leadRanges) + pair);
        if (range[0] == 0 || range[1] == 0) return;
        int code = range[0];
        while (code <= range[1]) {
            reinterpret_cast<volatile unsigned short*>(table->byte)[code] = 0x8000;
            ++code;
        }
    }
}
} // namespace

int LocaleCharacterCategory::Build(CodePageInformation* information) {
    if (Cell<unsigned>(NFS_AT(bss_009BADA0)) == 0) {
        PublishDefault();
        return 0;
    }
    // Preserve the accepted null-initialized early cleanup of the old owner.
    int* references = nullptr;
    CharacterClassTable* table = nullptr;
    char* sample = nullptr;
    if (CodePage() == 0 && LocaleCategoryValue::Read(0,
            LocaleIdentityFor(LocaleIdentityCategory::Character).language, 0x1004,
            &CodePageStorage()) != 0) {
        ReleasePartial(references, table, sample);
        return 1;
    }
    references = static_cast<int*>(memory::runtime::Allocate(4));
    table = static_cast<CharacterClassTable*>(memory::runtime::Allocate(0x300));
    sample = static_cast<char*>(memory::runtime::Allocate(0x101));
    if (references == nullptr || table == nullptr || sample == nullptr) {
        ReleasePartial(references, table, sample);
        return 1;
    }
    *reinterpret_cast<volatile int*>(references) = 0;
    FillSample(sample);
    using GetCodePageInfo = int NFS_STDCALL(unsigned, CodePageInformation*);
    const unsigned page = CodePage();
    GetCodePageInfo* const getInfo =
        Cell<GetCodePageInfo*>(NFS_IMPORT_AT(GetCPInfo));
    if (getInfo(page, information) == 0 ||
        Cell<unsigned>(reinterpret_cast<unsigned>(information)) > 5) {
        ReleasePartial(references, table, sample);
        return 1;
    }
    const unsigned lowMaximum =
        Cell<unsigned short>(reinterpret_cast<unsigned>(information));
    Cell<int>(NFS_AT(data_00907258)) = static_cast<int>(lowMaximum);
    if (Cell<int>(NFS_AT(data_00907258)) > 1)
        ClearLeadSamples(sample, *information);
    if (LocaleTextClassification::Classify(1, sample, 0x100,
            table->byte, 0, 0, 0) == 0) {
        ReleasePartial(references, table, sample);
        return 1;
    }
    reinterpret_cast<volatile CharacterClassTable*>(table)->endOfFile = 0;
    if (Cell<int>(NFS_AT(data_00907258)) > 1)
        MarkLeadClasses(table, *information);
    memory::Copy(table, reinterpret_cast<char*>(table) + 0x200, 0xfe);
    Cell<unsigned short*>(NFS_AT(data_00907294)) = table->byte;
    Cell<int*>(NFS_AT(bss_009C5090)) = references;
    Cell<unsigned short*>(NFS_AT(bss_009C508C)) = &table->endOfFile;
    memory::runtime::Release(sample);
    return 0;
}
} // namespace nfs::runtime
