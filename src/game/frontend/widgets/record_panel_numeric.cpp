#include "game/frontend/widgets/record_panel_numeric.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::frontend {
namespace {
constexpr unsigned Plain = 0x16a259, Number = 0x1744b3;
constexpr unsigned Underway = 0x163c76, Done = 0x1ca7c0;
}
void NativeMilestoneRecordPanel::Mark(unsigned state, bool spareWhenOpen) {
    if (state == 1) publication.Select(mark, Done);
    else if (state == 2) publication.Select(mark, Underway);
    else if (spareWhenOpen) publication.Select(spare, Done);
    else publication.Select(mark, Plain);
}
void NativeMilestoneRecordPanel::Close(MilestonePanelRecord& record, const char* text) {
    publication.Text(figure, text);
    publication.Select(figure, Number);
    if (record.state == 2) publication.Select(title, Underway);
}
void NativeMilestoneRecordPanel::Show(MilestonePanelRecord* record, unsigned mode) {
    publication.Prepare(*this, record, mode);
    if (!record) return;
    publication.Select(mark, Plain);
    publication.Select(spare, Plain);
    publication.Select(title, Number);
    if (meter) {
        publication.Select(meter, Number);
        publication.Bind(meter, record->source);
    }
    // Even a separator after every digit fits a finite binary32 pair in 158 bytes.
    // Keep the complete text rather than reproducing the legacy stack limit.
    char text[512];
    const unsigned kind = record->kind;
    if (kind == 0) {
        const int count = math::IntegerConversion::ToInt32(std::bit_cast<float>(unsigned(record->amount)));
        wording.Count(text, count);
        publication.Text(figure, text);
        publication.Select(figure, Number);
        Mark(record->state, false);
    } else if (kind == 1) {
        int count = math::WithPrecision([&]<class Real>() {
            auto scaled = math::RoundCalculation<Real>(math::Calculation(std::bit_cast<float>(unsigned(record->amount))) * 4000);
            return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(scaled + 0.5));
        });
        FormatElapsedTimeText(count, text, 0);
        publication.Text(figure, text);
        publication.Select(figure, Number);
        Mark(record->state, false);
    } else if (kind == 2) {
        const unsigned state = record->state;
        const bool pair = state != 1 && state != 2;
        const float limit = std::bit_cast<float>(unsigned(record->limit));
        float shown = 0;
        if (pair) {
            shown = std::bit_cast<float>(unsigned(record->amount));
            if (shown > limit) shown = limit;
        }
        wording.Numbers(text, shown, limit, pair);
        Close(*record, text);
        Mark(record->state, true);
    } else if (kind == 3 || kind == 4) {
        const unsigned state = record->state;
        const unsigned open = (mode & 0xffffff00u) | unsigned(state != 1 && state != 2);
        DescribeMilestone(wording, text, kind == 4 ? 0x5392e4fd : 0x033fa23a,
                          record->amount, record->limit, open);
        Close(*record, text);
        Mark(record->state, true);
    } else if (kind == 5) {
        publication.Select(figure, Plain);
        Mark(record->state, true);
    }
}
} // namespace nfs::frontend
