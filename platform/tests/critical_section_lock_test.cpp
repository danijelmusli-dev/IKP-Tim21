#include "pmq/core_testing/lock_contract.hpp"
#include "pmq/platform/critical_section_lock.hpp"

// Instanciranje mora biti u namespace-u gde je suite registrovan.
namespace pmq::core_testing {
namespace {

INSTANTIATE_TYPED_TEST_SUITE_P(CriticalSection, LockContract,
                               ::testing::Types<platform::CriticalSectionLock>);

} // namespace
} // namespace pmq::core_testing
