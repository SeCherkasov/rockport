#include "game/input/bindings/action_binding_runtime.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::init {

void Probe_6282e0() {
    ::nfs::input::DeviceRegistry::ProbePadNameSuffix();
}

unsigned NFS_STDCALL FieldOfKind(unsigned kind) {
    return ::nfs::input::DeviceRegistry::DeviceHandleForKind(kind);
}

unsigned RegisterByKind(void* object) {
    return ::nfs::input::DeviceRegistry::RegisterDevice(
        static_cast<::nfs::input::DeviceRegistrationPrefix*>(object));
}

void Init_628410() {
    ::nfs::input::DeviceRegistry::Initialize();
}

void Drain_6284a0() {
    ::nfs::input::DeviceRegistry::DrainEvents();
}

unsigned char HasObjects_628530() {
    return ::nfs::input::DeviceRegistry::HasPadObjects();
}

long double NFS_THISCALL ReadAxis_628940(void* /*self*/, int action, int slot) {
    return ::nfs::input::ActionBindingTable::Global().Evaluate(action, slot);
}

const char* NFS_STDCALL NameOfSingleton_628c60(unsigned kind) {
    return ::nfs::input::DeviceRegistry::NameForKind(kind);
}

}  // namespace nfs::init

namespace nfs::input {

void NFS_THISCALL ApplyDefaultPadBindings(void* /*self*/) {
    ActionBindingTable::Global().ApplyPadDefaults();
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006282e0, nfs::init::Probe_6282e0);
NFS_DIAGNOSTIC_CODE(0x006282e0, nfs::init::Probe_6282e0);
NFS_BIND_CODE(0x006283a0, nfs::init::FieldOfKind);
NFS_DIAGNOSTIC_CODE(0x006283a0, nfs::init::FieldOfKind);
NFS_BIND_CODE(0x006283d0, nfs::init::RegisterByKind);
NFS_DIAGNOSTIC_CODE(0x006283d0, nfs::init::RegisterByKind);
NFS_BIND_CODE(0x00628410, nfs::init::Init_628410);
NFS_DIAGNOSTIC_CODE(0x00628410, nfs::init::Init_628410);
NFS_BIND_CODE(0x006284a0, nfs::init::Drain_6284a0);
NFS_DIAGNOSTIC_CODE(0x006284a0, nfs::init::Drain_6284a0);
NFS_BIND_CODE(0x00628530, nfs::init::HasObjects_628530);
NFS_DIAGNOSTIC_CODE(0x00628530, nfs::init::HasObjects_628530);
NFS_BIND_CODE(0x00628940, nfs::init::ReadAxis_628940);
NFS_DIAGNOSTIC_CODE(0x00628940, nfs::init::ReadAxis_628940);
NFS_BIND_CODE(0x00628c60, nfs::init::NameOfSingleton_628c60);
NFS_DIAGNOSTIC_CODE(0x00628c60, nfs::init::NameOfSingleton_628c60);
NFS_BIND_CODE(0x0063cd80, nfs::input::ApplyDefaultPadBindings);
NFS_DIAGNOSTIC_CODE(0x0063cd80, nfs::input::ApplyDefaultPadBindings);
