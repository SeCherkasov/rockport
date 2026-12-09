#include "game/runtime/floating_point/exception_policy.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007da730, nfs::runtime::FloatingPointExceptionPolicy::SettleMasked);
NFS_DIAGNOSTIC_CODE(0x007da730, nfs::runtime::FloatingPointExceptionPolicy::SettleMasked);
NFS_BIND_CODE(0x007dab70, nfs::runtime::FloatingPointExceptionPolicy::Classify);
NFS_DIAGNOSTIC_CODE(0x007dab70, nfs::runtime::FloatingPointExceptionPolicy::Classify);
NFS_BIND_CODE(0x007daaf0, nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber);
NFS_DIAGNOSTIC_CODE(0x007daaf0, nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber);
NFS_BIND_CODE(0x007dac10, nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl);
NFS_DIAGNOSTIC_CODE(0x007dac10, nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl);
NFS_BIND_CODE(0x007daa50, nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr);
NFS_DIAGNOSTIC_CODE(0x007daa50, nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr);
