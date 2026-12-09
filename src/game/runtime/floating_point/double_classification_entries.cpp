#include "game/runtime/floating_point/double_classification.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007ca190, nfs::runtime::DoubleClassification::IsFinite);
NFS_DIAGNOSTIC_CODE(0x007ca190, nfs::runtime::DoubleClassification::IsFinite);
NFS_BIND_CODE(0x007ca1f0, nfs::runtime::DoubleClassification::Classify);
NFS_DIAGNOSTIC_CODE(0x007ca1f0, nfs::runtime::DoubleClassification::Classify);
