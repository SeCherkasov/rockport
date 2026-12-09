#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One message out of five arguments is answered, and only that one: a flag is
// set and a line of text goes to the object the global names.
template <unsigned Message, auto Object, auto Text, auto Flag,
          unsigned Value>
void NFS_STDCALL OnMessageAnnounce(unsigned, unsigned message, unsigned,
                                   unsigned, unsigned) {
    if (message != Message) {
        return;
    }
    *reinterpret_cast<unsigned char*>(Flag.Address()) = Value;
    ::nfs::frontend::ScreenPackageStack::Switch(
        *reinterpret_cast<void**>(Object.Address()),
        reinterpret_cast<const char*>(Text.Address()), 0u, 0u, 0u);
}

// A counted field of a record, scaled. The original loads it with `fild`, which
// reads a 32-bit word signed, and repairs a negative answer by adding 2^32 --
// so the field is an unsigned count of milliseconds and the second constant,
// 0.001, turns it into seconds. Both constants stay reads of the image rather
// than literals: they are the same floats the original multiplies by, and
// `make consts` looks for them here.
template <unsigned Offset>
float NFS_THISCALL FieldAsFloat(void* self, unsigned index) {
    int value = At<int>(static_cast<unsigned char*>(self) + index * 48u,
                        Offset);
    float number = static_cast<float>(value);
    if (value < 0) {
        number += *reinterpret_cast<const float*>(NFS_AT_INT(sharedUnsigned32WrapFloat));
    }
    return number * *reinterpret_cast<const float*>(NFS_AT_INT(earlySharedFloat0p001));
}

}  // namespace nfs::shape11

namespace {

NFS_BIND_CODE(0x0053a6a0, nfs::shape11::OnMessageAnnounce<0xc407210u, NFS_COPY_LOCATION(publishedFrontendController), NFS_COPY_LOCATION(rdata_0089B044), NFS_COPY_LOCATION(bss_0091CA86), 0x1u>);
NFS_DIAGNOSTIC_CODE(0x0053a6a0, nfs::shape11::OnMessageAnnounce<0xc407210u, NFS_COPY_LOCATION(publishedFrontendController), NFS_COPY_LOCATION(rdata_0089B044), NFS_COPY_LOCATION(bss_0091CA86), 0x1u>);
NFS_BIND_CODE(0x0053cf20, nfs::shape11::OnMessageAnnounce<0xc407210u, NFS_COPY_LOCATION(publishedFrontendController), NFS_COPY_LOCATION(rdata_0089E008), NFS_COPY_LOCATION(bss_0091CA87), 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0053cf20, nfs::shape11::OnMessageAnnounce<0xc407210u, NFS_COPY_LOCATION(publishedFrontendController), NFS_COPY_LOCATION(rdata_0089E008), NFS_COPY_LOCATION(bss_0091CA87), 0x0u>);
NFS_BIND_CODE(0x0078e6d0, nfs::shape11::FieldAsFloat<0x44u>);
NFS_DIAGNOSTIC_CODE(0x0078e6d0, nfs::shape11::FieldAsFloat<0x44u>);
NFS_BIND_CODE(0x0078e740, nfs::shape11::FieldAsFloat<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0078e740, nfs::shape11::FieldAsFloat<0x48u>);

}  // namespace
