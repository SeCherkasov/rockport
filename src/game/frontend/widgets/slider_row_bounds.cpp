#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {
void ElementExtent_515520(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);

namespace {
struct RowBox {
    float x;
    float y;
    float width;
    float height;

    static RowBox Read(OptionRow* row) {
        auto* fields = static_cast<volatile OptionRow*>(row);
        RowBox box;
        box.y = fields->originY;
        box.x = fields->originX;
        box.height = fields->extentY;
        box.width = fields->extentX;
        return box;
    }
};

// A native FSTP DWORD rounds each accepted maximum, while comparisons use
// the wide sum. Minima replace on equality and unordered inputs as well.
float Rounded(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

struct BoundsAccumulator {
    float top;
    float bottom;
    long double left;
    float right;

    void Include(const RowBox& box, bool pendingElement) {
        if (!(static_cast<long double>(top) < box.y)) top = box.y;
        const long double bottomEdge = pendingElement
            ? static_cast<long double>(box.height) + box.y
            : static_cast<long double>(box.y) + box.height;
        if (!(static_cast<long double>(bottom) > bottomEdge)) bottom = Rounded(bottomEdge);
        if (!(left < box.x)) left = box.x;
        const long double rightEdge = static_cast<long double>(box.width) + box.x;
        if (!(static_cast<long double>(right) > rightEdge)) right = Rounded(rightEdge);
    }
};
}  // namespace

void SliderRowList::MeasureBounds() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->region != nullptr) return;
    auto* row = static_cast<OptionRow*>(NodeOf(fields->rows.next));
    auto* const end = static_cast<OptionRow*>(NodeOf(&rows));

    // The native seed is read before testing the sentinel, and uses the
    // previous list extents. The first row is included again by the walk.
    RowBox first = RowBox::Read(row);
    BoundsAccumulator bounds;
    bounds.top = first.y;
    bounds.bottom = Rounded(static_cast<long double>(first.y) + fields->extentY);
    bounds.left = first.x;
    bounds.right = Rounded(static_cast<long double>(first.x) + fields->extentX);
    while (row != end) {
        bounds.Include(RowBox::Read(row), false);
        row = static_cast<OptionRow*>(NodeOf(
            static_cast<volatile OptionRowLink*>(LinkOf(row))->next));
    }

    void* element = fields->pending;
    if (element != nullptr) {
        RowBox box;
        ElementOrigin_514fd0(element, &box.x, &box.y);
        // Origin can replace the published pending element.
        ElementExtent_515520(fields->pending, &box.width, &box.height);
        bounds.Include(box, true);
    }

    fields->originX = static_cast<float>(bounds.left);
    const long double width = static_cast<long double>(bounds.right) - bounds.left;
    fields->originY = bounds.top;
    fields->extentX = Rounded(__builtin_fabsl(width));
    fields->extentY = Rounded(__builtin_fabsl(
        static_cast<long double>(bounds.bottom) - bounds.top));
}

}  // namespace nfs::frontend
