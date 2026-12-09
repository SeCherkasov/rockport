#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"

// Two more import thunks of TAPI32.dll, the pair that brackets a TAPI line
// (belongs next to src/game/net/serial/tapiimports.cpp): six bytes of
// `jmp DWORD PTR ds:<IAT slot>` each, called by the line thread body
// 0x0084D980 and the line shutdown 0x0084DA30. The body reads the slot at
// every call and calls through it with the import's documented arguments,
// stdcall (LONG WINAPI), so the import clears the words exactly as it does
// behind the original jump.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008620FE, 6 bytes. lineInitialize (slot 0x008902FC): app out,
// instance, callback, application name, device count out. stdcall, five
// words (0x0084D980 pushes five and does not clean).
using Initialize8620feFn = long NFS_STDCALL(unsigned* app, void* instance,
                                            TapiApi::Callback* callback,
                                            const char* name,
                                            unsigned* devices);

long NFS_STDCALL TapiApi::Initialize(unsigned* app, void* instance,
                                       TapiApi::Callback* callback, const char* name,
                                       unsigned* devices) {
    return Global<Initialize8620feFn*>(NFS_IMPORT_AT(lineInitialize))(app, instance, callback,
                                                    name, devices);
}

// 0x00862104, 6 bytes. lineShutdown (slot 0x008902F8): app. stdcall, one
// word.
using Shutdown862104Fn = long NFS_STDCALL(unsigned app);

long NFS_STDCALL TapiApi::Shutdown(unsigned app) {
    return Global<Shutdown862104Fn*>(NFS_IMPORT_AT(lineShutdown))(app);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008620fe, nfs::net::TapiApi::Initialize);
NFS_DIAGNOSTIC_CODE(0x008620fe, nfs::net::TapiApi::Initialize);
NFS_BIND_CODE(0x00862104, nfs::net::TapiApi::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00862104, nfs::net::TapiApi::Shutdown);
