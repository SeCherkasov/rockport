#include "game/frontend/legacy/costtostate.h"
#include "game/frontend/packages/fepackage.h"

#include "core/hook.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}

namespace nfs::frontend {

// Native 5668F0 consumes one unread word and returns with RET4.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CostToState::Update(CostToState* counter, void* unread) {
    (void)unread;
    if (counter->field_48 == nullptr) {
        return;
    }

    const char* state;
    const int count = counter->field_44;
    if (count > 0) {
        counter->field_44 = count - 1;
        PublishField_515c00(counter->field_4c, 0x3dd874c5u);
        FEString::Format(counter->field_48,
                         reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
                         counter->field_3c);
        if (counter->field_38 != 0) {
            return;
        }
        counter->field_38 = 1;
        state = reinterpret_cast<const char*>(NFS_AT(rdata_0089CD50));
    } else {
        if (counter->field_38 == 0) {
            return;
        }
        counter->field_38 = 0;
        state = reinterpret_cast<const char*>(NFS_AT(rdata_0089CD6C));
    }
    counter->SelectPresentation(state);
}

void CostToState::SelectPresentation(const char* state) {
    void* const screen = field_10;
    const unsigned entry = str::HashUpperUnsigned(state);
    const unsigned group = str::HashUpperUnsigned(reinterpret_cast<const char*>(
        NFS_AT(rdata_008A04A4, offsetof(copy::Rdata_008A04A4, field_04))));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(static_cast<const char*>(screen), group, entry, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005668f0, nfs::frontend::CostToState::Update);
NFS_DIAGNOSTIC_CODE(0x005668f0, nfs::frontend::CostToState::Update);
