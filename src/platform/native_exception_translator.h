#pragma once

#define NFS_INVOKE_EXCEPTION_TRANSLATOR_SYMBOL "nfs_invoke_structured_exception_translator"

namespace nfs::platform {

// A translator can resume through the registered native frame.
int InvokeStructuredExceptionTranslator(void* exception, void* registration,
                                         void* context, void* dispatcher,
                                         void* info, int depth, void* marker)
    __asm__(NFS_INVOKE_EXCEPTION_TRANSLATOR_SYMBOL);

}  // namespace nfs::platform
