#pragma once

#if defined(__x86_64__)
#include "platform/fp_environment.h"
#endif

namespace nfs::math {

// Native wide replies use the binary64 ABI. Kernels select float or double
// internally; the comparison build keeps the original x87 register ABI.
#if defined(__x86_64__)
using Calculation = double;
#else
using Calculation = long double;
#endif

// Select once on a mathematical function boundary, keeping the loop and its
// arithmetic entirely ordinary float (PC24) or double (startup PC53).
template<class Operation>
decltype(auto) WithPrecision(Operation&& operation) {
#if defined(__x86_64__)
    if (::nfs::platform::CurrentPrecision() == ::nfs::platform::NativeFpPrecision::Single)
        return operation.template operator()<float>();
    return operation.template operator()<double>();
#else
    return operation.template operator()<long double>();
#endif
}

} // namespace nfs::math
