#include "pmq/core_testing/lock_contract.hpp"
#include "pmq/core_testing/std_mutex_lock.hpp"

namespace pmq::core_testing {
namespace {

INSTANTIATE_TYPED_TEST_SUITE_P(StdMutex, LockContract, ::testing::Types<StdMutexLock>);

} // namespace
} // namespace pmq::core_testing
