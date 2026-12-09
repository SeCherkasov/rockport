#include "core/field.h"
#include "platform/imports.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/input/bindings/pad_registrations.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
void Bump_627c40(char* text, int size);
}  // namespace nfs::init
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// ControlName, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace
// 0x006280C0. Cdecl (text, room, device, binding), bare `ret`: the name of
// one bound control, called only from 0x00628230. The text starts empty
// (0x00460CA0 with the empty string at 0x00890978). Device 1 is the
// DirectInput device at +0x218 of 0x0091F1D8 with the binding's +0x04 as
// the instance, any other the device at +0x218 of 0x0091F150 with +0x08.
// The binding kind +0x00 picks the object type: 1-2 a button (4), 3 the
// point of view (0x10, instance zero), 4-5 an axis (2), 6-7 an axis three
// further on, 8-9 the next axis, anything else 0x80. GetObjectInfo (slot
// 0x38) fills a 0x13C-byte instance record by id; on success its name at
// +0x20 is widened (MultiByteToWideChar, code page zero, into 0x104 wide
// characters) and packed into the text (0x0057E8A0). Kind 2 then passes
// through 0x00627C40, and "LEER" is spelled out as "LEERTASTE".
using KeyCopyFn = char*(char* destination, const char* source, int room);
using KeyInfoFn = long NFS_STDCALL(void* device, void* info, unsigned id,
                                   unsigned how);
using KeyWidenFn = int NFS_STDCALL(unsigned page, unsigned flags,
                                   const char* text, int length,
                                   short* wide, int room);
using KeyPackFn = unsigned(char* destination, int room, const short* source);
using KeyFixFn = void(char* text, int room);
using KeyCompareFn = int(const char* left, const char* right);

void ControlName_6280c0(char* text, int room, int device,
                        const int* binding) {
    ::nfs::CodeAt<KeyCopyFn>(0x00460ca0u)(
        text, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), room);
    void* input;
    unsigned instance;
    if (device == 1) {
        input = At<void*>(::nfs::input::KeyboardRegistrationStorage(), 0x218);
        instance = static_cast<unsigned>(binding[1]);
    } else {
        input = At<void*>(::nfs::input::PadRegistrations::Global().slots[0], 0x218);
        instance = static_cast<unsigned>(binding[2]);
    }
    unsigned type;
    switch (binding[0]) {
    case 1:
    case 2:
        type = 4u;
        break;
    case 3:
        type = 0x10u;
        instance = 0u;
        break;
    case 4:
    case 5:
        type = 2u;
        break;
    case 6:
    case 7:
        type = 2u;
        instance += 3u;
        break;
    case 8:
    case 9:
        type = 2u;
        instance += 1u;
        break;
    default:
        type = 0x80u;
        break;
    }
    const unsigned id = ((instance & 0xffffu) << 8) | type;
    alignas(4) unsigned char info[0x13c];
    FillWords(info, 0u, 0x4fu);
    At<unsigned>(info, 0x0) = 0x13cu;
    if (Slot<KeyInfoFn>(input, 0x38)(input, info, id, 2u) != 0) {
        return;
    }
    short wide[0x104];
    FillWords(wide, 0u, 0x82u);
    Global<KeyWidenFn*>(NFS_IMPORT_AT(MultiByteToWideChar))(
        0u, 0u, reinterpret_cast<const char*>(info + 0x20), -1, wide,
        0x104);
    CodeAt<KeyPackFn>(0x0057e8a0u)(text, room, wide);
    if (binding[0] == 2) {
        ::nfs::Named<KeyFixFn>(&::nfs::init::Bump_627c40)(text, room);
    }
    if (::nfs::Named<KeyCompareFn>(&::nfs::str::Compare)(
            text, reinterpret_cast<const char*>(NFS_AT(rdata_008A7A50))) == 0) {
        ::nfs::CodeAt<KeyCopyFn>(0x00460ca0u)(
            text, reinterpret_cast<const char*>(NFS_AT(rdata_008A7A44)), room);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006280c0, nfs::init::ControlName_6280c0);
NFS_DIAGNOSTIC_CODE(0x006280c0, nfs::init::ControlName_6280c0);
