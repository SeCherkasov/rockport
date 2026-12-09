#include "game/frontend/packages/package_reader.h"
#include "game/frontend/widgets/fe_list.h"
#include "game/frontend/types/fe_color_channels.h"

namespace nfs::frontend {
namespace {
enum class LayoutTag : unsigned {
    CellColor = 0x6343, CellKind = 0x5443, Dimensions = 0x644c,
    CellThird = 0x7243, CellQuad = 0x6943, CellPair = 0x7343,
    CellText = 0x7443, Flag4 = 0x774c
};
class LayoutRecord {
public:
    explicit LayoutRecord(const package_reading::RecordChunk* record)
        : bytes(reinterpret_cast<const unsigned char*>(record)) {}
    unsigned Word(unsigned offset) const {
        return *reinterpret_cast<const volatile unsigned*>(bytes + offset);
    }
    const unsigned short* Text() const {
        return reinterpret_cast<const unsigned short*>(bytes + 4);
    }
private:
    const unsigned char* bytes;
};
}
void PackageReader::ResetLayoutGrid(FEList* grid,
                                    const package_reading::RecordChunk* source) {
    const LayoutRecord record(source);
    grid->ResizeColumns(record.Word(4));
    // ResizeColumns may update the source; the row count is a later read.
    grid->ResizeRows(record.Word(8));
    auto* const reader = static_cast<volatile PackageReader*>(this);
    reader->layoutCellIndex = ~0u;
    reader->layoutRowIndex = ~0u;
    reader->layoutColumnIndex = ~0u;
    grid->SetCurrentColumn(0);
    grid->SetCurrentRow(0);
}
void PackageReader::ApplyLayoutCell(const package_reading::RecordChunk* source,
    FEList* grid, unsigned tag, volatile unsigned* scratch) {
    const LayoutRecord record(source);
    switch (static_cast<LayoutTag>(tag)) {
    case LayoutTag::CellColor: {
        auto* const reader = static_cast<volatile PackageReader*>(this);
        const unsigned next = reader->layoutCellIndex + 1u;
        reader->layoutCellIndex = next;
        if (next != 0) grid->StepColumnFirst();
        // The color constructor and cell setter share the native S-10 buffer.
        auto* const channels = reinterpret_cast<FEColorChannels*>(
            const_cast<unsigned*>(scratch));
        channels->AssignPacked(record.Word(4));
        grid->SetCellPackedWord(channels);
        return;
    }
    case LayoutTag::CellKind:
        grid->SetCellKind(record.Word(4));
        return;
    case LayoutTag::Dimensions:
        ResetLayoutGrid(grid, source);
        return;
    case LayoutTag::CellThird:
        grid->SetCellTriple(0, 0, record.Word(4));
        return;
    case LayoutTag::CellQuad: {
        const unsigned second = record.Word(8);
        const unsigned first = record.Word(4);
        const unsigned third = record.Word(12);
        scratch[1] = second;
        scratch[0] = first;
        const unsigned fourth = record.Word(16);
        scratch[2] = third;
        scratch[3] = fourth;
        grid->SetCellQuad(const_cast<const unsigned*>(scratch));
        return;
    }
    case LayoutTag::CellPair: {
        const unsigned second = record.Word(8);
        const unsigned first = record.Word(4);
        scratch[1] = second;
        scratch[0] = first;
        grid->SetCellPair(const_cast<const unsigned*>(scratch));
        return;
    }
    case LayoutTag::CellText:
        grid->SetCellText(record.Text());
        return;
    case LayoutTag::Flag4: {
        // Native SETNE changes AL of the 0x774c tag before the full word push.
        // The typed native boundary consumes its low byte; retain that packet.
        const unsigned packet = 0x7700u | static_cast<unsigned>(record.Word(4) != 0);
        FEList::SetFlag4Storage(grid, packet);
        return;
    }
    default:
        return;
    }
}
}  // namespace nfs::frontend
