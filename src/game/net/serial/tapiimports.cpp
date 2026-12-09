#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"

// Import thunks of TAPI32.dll the modem line code calls (net/socket.cpp,
// net/edtapicallback.cpp, net/tapilinelist.cpp): six bytes of
// `jmp DWORD PTR ds:<IAT slot>` each. The body reads the slot at every
// call and calls through it with the import's documented arguments, all
// stdcall (LONG WINAPI), so the import clears the words exactly as it does
// behind the original jump. Arities were checked against the `ret N` of
// each export.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008620DA, 6 bytes. lineOpen (slot 0x00890314): app, device, line out,
// API version, extension version, callback instance, privileges, media
// modes, call params. stdcall, nine words, `ret 0x24`.
using Open8620daFn = long NFS_STDCALL(unsigned app, unsigned device,
                                      unsigned* line, unsigned api,
                                      unsigned ext, unsigned instance,
                                      unsigned privileges, unsigned media,
                                      const void* params);

long NFS_STDCALL TapiApi::Open(unsigned app, unsigned device,
                                 unsigned* line, unsigned api, unsigned ext,
                                 unsigned instance, unsigned privileges,
                                 unsigned media, const void* params) {
    return Global<Open8620daFn*>(NFS_IMPORT_AT(lineOpen))(app, device, line, api, ext,
                                              instance, privileges, media,
                                              params);
}

// 0x008620E0, 6 bytes. lineNegotiateAPIVersion (slot 0x00890310): app,
// device, low, high, version out, extension id out. stdcall, six words,
// `ret 0x18`.
using Negotiate8620e0Fn = long NFS_STDCALL(unsigned app, unsigned device,
                                           unsigned low, unsigned high,
                                           unsigned* version, void* ext_id);

long NFS_STDCALL TapiApi::NegotiateVersion(unsigned app,
                                                unsigned device,
                                                unsigned low, unsigned high,
                                                unsigned* version,
                                                void* ext_id) {
    return Global<Negotiate8620e0Fn*>(NFS_IMPORT_AT(lineNegotiateAPIVersion))(app, device, low, high,
                                                   version, ext_id);
}

// 0x008620E6, 6 bytes. lineClose (slot 0x0089030C): line. stdcall, one
// word, `ret 0x4`.
using Close8620e6Fn = long NFS_STDCALL(unsigned line);

long NFS_STDCALL TapiApi::Close(unsigned line) {
    return Global<Close8620e6Fn*>(NFS_IMPORT_AT(lineClose))(line);
}

// 0x008620EC, 6 bytes. lineGetID (slot 0x00890308): line, address id,
// call, select, VARSTRING out, device class. stdcall, six words,
// `ret 0x18`.
using GetId8620ecFn = long NFS_STDCALL(unsigned line, unsigned address,
                                       unsigned call, unsigned select,
                                       void* out, const char* device_class);

long NFS_STDCALL TapiApi::DeviceId(unsigned line, unsigned address,
                                  unsigned call, unsigned select, void* out,
                                  const char* device_class) {
    return Global<GetId8620ecFn*>(NFS_IMPORT_AT(lineGetID))(line, address, call, select,
                                               out, device_class);
}

// 0x008620F2, 6 bytes. lineMakeCall (slot 0x00890304): line, call out,
// destination, country code, call params. stdcall, five words, `ret 0x14`.
using MakeCall8620f2Fn = long NFS_STDCALL(unsigned line, unsigned* call,
                                          const char* destination,
                                          unsigned country,
                                          const void* params);

long NFS_STDCALL TapiApi::MakeCall(unsigned line, unsigned* call,
                                     const char* destination,
                                     unsigned country, const void* params) {
    return Global<MakeCall8620f2Fn*>(NFS_IMPORT_AT(lineMakeCall))(line, call, destination,
                                                  country, params);
}

// 0x008620F8, 6 bytes. lineAnswer (slot 0x00890300): call, user info,
// size. stdcall, three words, `ret 0xC`.
using Answer8620f8Fn = long NFS_STDCALL(unsigned call, const char* info,
                                        unsigned size);

long NFS_STDCALL TapiApi::Answer(unsigned call, const char* info,
                                   unsigned size) {
    return Global<Answer8620f8Fn*>(NFS_IMPORT_AT(lineAnswer))(call, info, size);
}

// 0x0086210A, 6 bytes. lineGetDevCaps (slot 0x008902F4): app, device,
// API version, extension version, LINEDEVCAPS out. stdcall, five words,
// `ret 0x14`.
using DevCaps86210aFn = long NFS_STDCALL(unsigned app, unsigned device,
                                         unsigned api, unsigned ext,
                                         void* caps);

long NFS_STDCALL TapiApi::DeviceCapabilities(unsigned app, unsigned device,
                                       unsigned api, unsigned ext,
                                       void* caps) {
    return Global<DevCaps86210aFn*>(NFS_IMPORT_AT(lineGetDevCaps))(app, device, api, ext,
                                                 caps);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008620da, nfs::net::TapiApi::Open);
NFS_DIAGNOSTIC_CODE(0x008620da, nfs::net::TapiApi::Open);
NFS_BIND_CODE(0x008620e0, nfs::net::TapiApi::NegotiateVersion);
NFS_DIAGNOSTIC_CODE(0x008620e0, nfs::net::TapiApi::NegotiateVersion);
NFS_BIND_CODE(0x008620e6, nfs::net::TapiApi::Close);
NFS_DIAGNOSTIC_CODE(0x008620e6, nfs::net::TapiApi::Close);
NFS_BIND_CODE(0x008620ec, nfs::net::TapiApi::DeviceId);
NFS_DIAGNOSTIC_CODE(0x008620ec, nfs::net::TapiApi::DeviceId);
NFS_BIND_CODE(0x008620f2, nfs::net::TapiApi::MakeCall);
NFS_DIAGNOSTIC_CODE(0x008620f2, nfs::net::TapiApi::MakeCall);
NFS_BIND_CODE(0x008620f8, nfs::net::TapiApi::Answer);
NFS_DIAGNOSTIC_CODE(0x008620f8, nfs::net::TapiApi::Answer);
NFS_BIND_CODE(0x0086210a, nfs::net::TapiApi::DeviceCapabilities);
NFS_DIAGNOSTIC_CODE(0x0086210a, nfs::net::TapiApi::DeviceCapabilities);
