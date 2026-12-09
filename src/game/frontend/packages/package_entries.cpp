#include "game/frontend/packages/package_manager.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/packages/fepackagelist.h"
#include "core/hook.h"
#include "core/original.h"
#include <bit>

namespace nfs::frontend {
const char* NFS_STDCALL BaseName_572080(const char* path) {
    return FEPackageManager::BaseName(path);
}

void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path) {
    return static_cast<FEPackageManager*>(self)->FindData(path);
}

bool NFS_THISCALL SetPackageArg_585920(void* /*self*/, unsigned name, unsigned argument) {
    return FEPackageManager::SetCurrentArgument(name, argument);
}

int NFS_THISCALL PackageLoaded_585950(void* self, void* package) {
    return std::bit_cast<int>(static_cast<FEPackageManager*>(self)->OnPackageLoaded(
        static_cast<FEPackage*>(package)));
}

void NFS_THISCALL Tick_5a8c20(void* self) {
    static_cast<FEPackageManager*>(self)->Tick();
}

unsigned char NFS_THISCALL SetPackageFlag_59abe0(
    void* self,
    const char* path,
    unsigned char value) {
    return static_cast<FEPackageManager*>(self)->SetPackageFlag(path, value);
}

void NFS_THISCALL TellListeners_5a8b00(void* self, unsigned key) {
    static_cast<FEPackageManager*>(self)->NotifyListeners(key);
}

void NFS_THISCALL Unload_5855b0(void* self) {
    static_cast<FEPackageData*>(self)->Unload();
}

void NFS_THISCALL Relay_585700(
    void* self,
    unsigned first,
    unsigned second,
    unsigned third,
    unsigned key) {
    static_cast<FEPackageManager*>(self)->Relay(first, second, third, key);
}

void NFS_THISCALL Unload_585a50(void* self, unsigned key, unsigned unused) {
    static_cast<void>(unused);
    static_cast<FEPackageManager*>(self)->UnloadByHeader(key);
}

void* NFS_THISCALL FEPackageManager_SetPermanent(
    void* self,
    const char* name,
    unsigned short value) {
    return static_cast<FEPackageManager*>(self)->SetPermanent(name, value);
}

bool NFS_THISCALL TestWord_591e30(void* self, const char* name) {
    return static_cast<FEPackageManager*>(self)->UsesIdleList(name);
}

void* NFS_THISCALL FEPackageManager_SetUseIdleList(
    void* self,
    const char* name,
    unsigned char value) {
    return static_cast<FEPackageManager*>(self)->SetUseIdleList(name, value);
}

unsigned NFS_THISCALL Field1c_591e70(void* self, const char* name) {
    return static_cast<FEPackageManager*>(self)->HandlerWord(name);
}

void* FieldOfNamed_591e90(const char* name) {
    return FEPackageManager::CurrentHandler(name);
}

void* NFS_THISCALL LookupField20(void* table, void* key) {
    return static_cast<FEPackageManager*>(table)->FindPackage(
        static_cast<const char*>(key));
}

void* NFS_STDCALL FindByName_5b5b10(const char* name, void* head) {
    return FEPackageList::FindNamedNode(name, head);
}

void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name) {
    return static_cast<FEPackageList*>(self)->FindByName(name);
}


void* NFS_THISCALL InsertSorted_5b2100(void* self, void* node) {
    return static_cast<FEPackageList*>(self)->InsertSorted(
        static_cast<FEPackage*>(node));
}

unsigned char NFS_THISCALL ForAllChildren_5b1510(void* self, void* object, void* visitor) {
    return static_cast<FEPackage*>(self)->VisitChildren(object, visitor);
}

unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor) {
    return static_cast<FEPackage*>(self)->VisitObjects(visitor);
}

void* PayloadOf_5720b0(void* self) {
    return static_cast<FEPackage*>(self)->RenderInfo();
}

void VisitPackage_5167e0(void* package) {
    static_cast<FEPackage*>(package)->VisitRenderBindings();
}

void* NFS_THISCALL AddRecord_5859e0(void* /*self*/, void* header, unsigned unused) {
    static_cast<void>(unused);
    return FEPackageManager::AddHeaderToCurrent(
        static_cast<FEPackageChunk*>(header));
}

}  // namespace nfs::frontend

namespace nfs::sweep22 {
using namespace nfs::frontend;

void* NFS_THISCALL ConstructRecord_585400(void* self, void* header) {
    return static_cast<FEPackageData*>(self)->Initialize(
        static_cast<FEPackageChunk*>(header));
}

unsigned NFS_THISCALL FEPackageData_Activate(void* self, void* page, void* extra) {
    return static_cast<FEPackageData*>(self)->Activate(
        static_cast<FEPackage*>(page), reinterpret_cast<unsigned>(extra));
}

int NFS_THISCALL SumPageHashes_585680(void* self) {
    return static_cast<FEPackageManager*>(self)->SumPageHashes();
}

void NFS_THISCALL ReleaseAll_585770(void* self, int keep) {
    static_cast<FEPackageManager*>(self)->ReleaseAll(keep);
}

bool CloseScreen_585ae0(void* header) {
    return FEPackageManager::CloseScreen(static_cast<FEPackageChunk*>(header));
}

}  // namespace nfs::sweep22

namespace nfs::sweep08 {
using namespace nfs::frontend;

void* NFS_THISCALL Construct_58bcc0(void* self) {
    return static_cast<FEPackageManager*>(self)->Initialize();
}

void* NFS_THISCALL FindByField18_5857e0(void* self, void* key) {
    return static_cast<FEPackageManager*>(self)->FindByHeader(
        static_cast<FEPackageChunk*>(key));
}

}  // namespace nfs::sweep08

NFS_BIND_CODE(0x00572080, nfs::frontend::BaseName_572080);
NFS_DIAGNOSTIC_CODE(0x00572080, nfs::frontend::BaseName_572080);
NFS_BIND_CODE(0x00585820, nfs::frontend::LiftFileToFront_585820);
NFS_DIAGNOSTIC_CODE(0x00585820, nfs::frontend::LiftFileToFront_585820);
NFS_BIND_CODE(0x00585920, nfs::frontend::SetPackageArg_585920);
NFS_DIAGNOSTIC_CODE(0x00585920, nfs::frontend::SetPackageArg_585920);
NFS_BIND_CODE(0x00585950, nfs::frontend::PackageLoaded_585950);
NFS_DIAGNOSTIC_CODE(0x00585950, nfs::frontend::PackageLoaded_585950);
NFS_BIND_CODE(0x005a8c20, nfs::frontend::Tick_5a8c20);
NFS_DIAGNOSTIC_CODE(0x005a8c20, nfs::frontend::Tick_5a8c20);
NFS_BIND_CODE(0x0059abe0, nfs::frontend::SetPackageFlag_59abe0);
NFS_DIAGNOSTIC_CODE(0x0059abe0, nfs::frontend::SetPackageFlag_59abe0);
NFS_BIND_CODE(0x005a8b00, nfs::frontend::TellListeners_5a8b00);
NFS_DIAGNOSTIC_CODE(0x005a8b00, nfs::frontend::TellListeners_5a8b00);
NFS_BIND_CODE(0x00585400, nfs::sweep22::ConstructRecord_585400);
NFS_DIAGNOSTIC_CODE(0x00585400, nfs::sweep22::ConstructRecord_585400);
NFS_BIND_CODE(0x005854e0, nfs::frontend::FEPackageData::Destroy);
NFS_DIAGNOSTIC_CODE(0x005854e0, nfs::frontend::FEPackageData::Destroy);
NFS_BIND_CODE(0x005855b0, nfs::frontend::Unload_5855b0);
NFS_DIAGNOSTIC_CODE(0x005855b0, nfs::frontend::Unload_5855b0);
NFS_BIND_CODE(0x00585700, nfs::frontend::Relay_585700);
NFS_DIAGNOSTIC_CODE(0x00585700, nfs::frontend::Relay_585700);
NFS_BIND_CODE(0x00585a50, nfs::frontend::Unload_585a50);
NFS_DIAGNOSTIC_CODE(0x00585a50, nfs::frontend::Unload_585a50);
NFS_BIND_CODE(0x00585520, nfs::sweep22::FEPackageData_Activate);
NFS_DIAGNOSTIC_CODE(0x00585520, nfs::sweep22::FEPackageData_Activate);
NFS_BIND_CODE(0x00585680, nfs::sweep22::SumPageHashes_585680);
NFS_DIAGNOSTIC_CODE(0x00585680, nfs::sweep22::SumPageHashes_585680);
NFS_BIND_CODE(0x00585770, nfs::sweep22::ReleaseAll_585770);
NFS_DIAGNOSTIC_CODE(0x00585770, nfs::sweep22::ReleaseAll_585770);
NFS_BIND_CODE(0x00585ae0, nfs::sweep22::CloseScreen_585ae0);
NFS_DIAGNOSTIC_CODE(0x00585ae0, nfs::sweep22::CloseScreen_585ae0);
NFS_BIND_CODE(0x0058bcc0, nfs::sweep08::Construct_58bcc0);
NFS_DIAGNOSTIC_CODE(0x0058bcc0, nfs::sweep08::Construct_58bcc0);
NFS_BIND_CODE(0x005857e0, nfs::sweep08::FindByField18_5857e0);
NFS_DIAGNOSTIC_CODE(0x005857e0, nfs::sweep08::FindByField18_5857e0);
NFS_BIND_CODE(0x0058bd00, nfs::frontend::FEPackageManager::Destroy);
NFS_DIAGNOSTIC_CODE(0x0058bd00, nfs::frontend::FEPackageManager::Destroy);
NFS_BIND_CODE(0x0058b060, nfs::frontend::FEPackageDataLink::Clear);
NFS_DIAGNOSTIC_CODE(0x0058b060, nfs::frontend::FEPackageDataLink::Clear);
NFS_BIND_CODE(0x0058bce0, nfs::frontend::FEPackageManager::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0058bce0, nfs::frontend::FEPackageManager::DeleteEntry);
NFS_BIND_CODE(0x00591d30, nfs::frontend::FEPackageData::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00591d30, nfs::frontend::FEPackageData::DeleteEntry);
NFS_BIND_CODE(0x00591e10, nfs::frontend::FEPackageManager_SetPermanent);
NFS_DIAGNOSTIC_CODE(0x00591e10, nfs::frontend::FEPackageManager_SetPermanent);
NFS_BIND_CODE(0x00591e30, nfs::frontend::TestWord_591e30);
NFS_DIAGNOSTIC_CODE(0x00591e30, nfs::frontend::TestWord_591e30);
NFS_BIND_CODE(0x00591e50, nfs::frontend::FEPackageManager_SetUseIdleList);
NFS_DIAGNOSTIC_CODE(0x00591e50, nfs::frontend::FEPackageManager_SetUseIdleList);
NFS_BIND_CODE(0x00591e70, nfs::frontend::Field1c_591e70);
NFS_DIAGNOSTIC_CODE(0x00591e70, nfs::frontend::Field1c_591e70);
NFS_BIND_CODE(0x00591e90, nfs::frontend::FieldOfNamed_591e90);
NFS_DIAGNOSTIC_CODE(0x00591e90, nfs::frontend::FieldOfNamed_591e90);
NFS_BIND_CODE(0x00591d90, nfs::frontend::LookupField20);
NFS_DIAGNOSTIC_CODE(0x00591d90, nfs::frontend::LookupField20);
NFS_BIND_CODE(0x005b5b10, nfs::frontend::FindByName_5b5b10);
NFS_DIAGNOSTIC_CODE(0x005b5b10, nfs::frontend::FindByName_5b5b10);
NFS_BIND_CODE(0x005b5b70, nfs::frontend::FindByName_5b5b70);
NFS_DIAGNOSTIC_CODE(0x005b5b70, nfs::frontend::FindByName_5b5b70);
NFS_BIND_CODE(0x005b2100, nfs::frontend::InsertSorted_5b2100);
NFS_DIAGNOSTIC_CODE(0x005b2100, nfs::frontend::InsertSorted_5b2100);
NFS_BIND_CODE(0x005b1510, nfs::frontend::ForAllChildren_5b1510);
NFS_DIAGNOSTIC_CODE(0x005b1510, nfs::frontend::ForAllChildren_5b1510);
NFS_BIND_CODE(0x005b1560, nfs::frontend::VisitRowsUntilRefused_5b1560);
NFS_DIAGNOSTIC_CODE(0x005b1560, nfs::frontend::VisitRowsUntilRefused_5b1560);
NFS_BIND_CODE(0x005720b0, nfs::frontend::PayloadOf_5720b0);
NFS_DIAGNOSTIC_CODE(0x005720b0, nfs::frontend::PayloadOf_5720b0);
NFS_BIND_CODE(0x005167e0, nfs::frontend::VisitPackage_5167e0);
NFS_DIAGNOSTIC_CODE(0x005167e0, nfs::frontend::VisitPackage_5167e0);
NFS_BIND_CODE(0x005859e0, nfs::frontend::AddRecord_5859e0);
NFS_DIAGNOSTIC_CODE(0x005859e0, nfs::frontend::AddRecord_5859e0);
