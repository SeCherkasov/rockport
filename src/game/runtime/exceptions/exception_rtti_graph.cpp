#include "game/runtime/exceptions/exception_rtti_graph.h"

namespace nfs::runtime {
namespace {

constexpr auto exceptionType = &nativeExceptionTypeCatalog.exception;
constexpr auto badCastType = &nativeExceptionTypeCatalog.badCast;
constexpr auto badTypeIdType = &nativeExceptionTypeCatalog.badTypeId;
constexpr auto nonRttiType = &nativeExceptionTypeCatalog.nonRttiObject;
constexpr auto typeInfoType = &nativeExceptionTypeCatalog.typeInfo;
constexpr auto lengthErrorType = &nativeExceptionTypeCatalog.lengthError;
constexpr auto logicErrorType = &nativeExceptionTypeCatalog.logicError;
constexpr auto outOfRangeType = &nativeExceptionTypeCatalog.outOfRange;

constexpr RttiBaseClass BaseClass(const void* type, unsigned containedBases) {
    return {type, containedBases, {0, -1, 0}, 0};
}

}  // namespace

constinit const ExceptionRttiStorage exceptionRttiStorage = {0, {
    "F:\\mw\\Speed\\PC\\CDMWCollectors\\NfsMWCollectorsRelease.pdb",
    {
        BaseClass(exceptionType, 0), {&exceptionRttiGraph.exception.base}, 0,
        {0, 0, 1, exceptionRttiGraph.exception.bases},
        {0, 0, 0, exceptionType, &exceptionRttiGraph.exception.hierarchy},
    },
    {
        BaseClass(badCastType, 1), {&exceptionRttiGraph.badCast.base, &exceptionRttiGraph.exception.base}, 0,
        {0, 0, 2, exceptionRttiGraph.badCast.bases},
        {0, 0, 0, badCastType, &exceptionRttiGraph.badCast.hierarchy},
    },
    {
        BaseClass(badTypeIdType, 1), {&exceptionRttiGraph.badTypeId.base, &exceptionRttiGraph.exception.base}, 0,
        {0, 0, 2, exceptionRttiGraph.badTypeId.bases},
        {0, 0, 0, badTypeIdType, &exceptionRttiGraph.badTypeId.hierarchy},
    },
    {
        BaseClass(nonRttiType, 2),
        {&exceptionRttiGraph.nonRttiObject.base, &exceptionRttiGraph.badTypeId.base, &exceptionRttiGraph.exception.base}, 0,
        {0, 0, 3, exceptionRttiGraph.nonRttiObject.bases},
        {0, 0, 0, nonRttiType, &exceptionRttiGraph.nonRttiObject.hierarchy},
    },
    {
        BaseClass(typeInfoType, 0), {&exceptionRttiGraph.typeInfo.base}, 0,
        {0, 0, 1, exceptionRttiGraph.typeInfo.bases},
        {0, 0, 0, typeInfoType, &exceptionRttiGraph.typeInfo.hierarchy},
    },
    BaseClass(logicErrorType, 1),
    {
        BaseClass(lengthErrorType, 2),
        {&exceptionRttiGraph.lengthError.base, &exceptionRttiGraph.logicErrorBase, &exceptionRttiGraph.exception.base}, 0,
        {0, 0, 3, exceptionRttiGraph.lengthError.bases},
        {0, 0, 0, lengthErrorType, &exceptionRttiGraph.lengthError.hierarchy},
    },
    {&exceptionRttiGraph.logicErrorBase, &exceptionRttiGraph.exception.base}, 0,
    {0, 0, 2, exceptionRttiGraph.logicErrorBases},
    {0, 0, 0, logicErrorType, &exceptionRttiGraph.logicErrorHierarchy},
    {
        BaseClass(outOfRangeType, 2),
        {&exceptionRttiGraph.outOfRange.base, &exceptionRttiGraph.logicErrorBase, &exceptionRttiGraph.exception.base}, 0,
        {0, 0, 3, exceptionRttiGraph.outOfRange.bases},
        {0, 0, 0, outOfRangeType, &exceptionRttiGraph.outOfRange.hierarchy},
    },
    {},
}};

// Diagnostic label for the original-image comparison. No vtable depends on it.
asm(".globl rdata_008C84B4\n"
    ".set rdata_008C84B4,nfs_runtime_exception_rtti+4");

}  // namespace nfs::runtime
