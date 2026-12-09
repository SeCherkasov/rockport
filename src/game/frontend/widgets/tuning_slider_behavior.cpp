#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/tuning_slider.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned key);
void* SelectByName(const char* package, const void* key);

namespace {

void Play(void* node, unsigned script) {
    ::nfs::frontend::FEObject::SelectScriptByHash(reinterpret_cast<::nfs::frontend::FEObject*>(node), script, 1);
}

}  // namespace

void TuningSlider::Refresh() {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    const unsigned key = fields->captionKey;
    void* const caption = fields->label;
    PublishField_515c00(caption, key);
    const long double current = fields->value;
    const long double numerator = current - fields->minimum;
    void* const output = fields->valueText;
    const long double high = fields->maximum;
    const long double denominator = high - fields->minimum;
    const long double scale =
        *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatTen));
    volatile double percent = (numerator / denominator) * scale;
    ::nfs::frontend::FEString::Format(
        output, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C24)), percent);
    if (fields->enabled != 0) {
        Play(fields->label, 0x7ab5521au);
        Play(fields->group, 0x1744b3u);
    } else {
        Play(fields->label, 0x163c76u);
        Play(fields->group, 0x163c76u);
    }
    fields->left.Dispatch().updateGeometry(&left);
    fields->right.Dispatch().updateGeometry(&right);
}

void TuningSlider::Focus(unsigned contextWord) {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    void* const caption = fields->label;
    const unsigned captionKey =
        *reinterpret_cast<const volatile unsigned*>(
            static_cast<unsigned char*>(caption) + 0x10);
    using SelectCaption = void(unsigned, unsigned);
    ::nfs::CodeAt<SelectCaption>(0x00515e90u)(contextWord, captionKey);
    if (fields->enabled != 0) {
        Play(fields->label, 0x7ab5521au);
        Play(fields->group, 0x1744b3u);
    }
}

void TuningSlider::UnsetFocus() {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    if (fields->enabled != 0) {
        Play(fields->label, 0x7ab5521au);
        Play(fields->group, 0x1744b3u);
    } else {
        Play(fields->label, 0x163c76u);
        Play(fields->group, 0x163c76u);
    }
}

void* TuningSlider::ResolveGroup(const char* package, const void* rawKey) {
    void* const found = SelectByName(package, rawKey);
    static_cast<volatile TuningSlider*>(this)->group = found;
    return found;
}

void TuningSlider::InitializeArrows(void* package, const char* stem) {
    InitializeArrowsBorrowed(&package, stem);
}

void TuningSlider::InitializeArrowsBorrowed(
    void* const volatile* package, const char* stem) {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    using Format = int(char*, unsigned, const char*, ...);
    char name[0x20];
    ::nfs::CodeAt<Format>(0x004647e0u)(
        name, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C38)), stem);
    // 575E6E reads S4 after formatting, then holds it for both controls.
    void* const heldPackage = *package;
    fields->left.Dispatch().bind(&left, heldPackage, name);
    ::nfs::CodeAt<Format>(0x004647e0u)(
        name, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_008A0C2C)), stem);
    fields->right.Dispatch().bind(&right, heldPackage, name);
}

}  // namespace nfs::frontend
