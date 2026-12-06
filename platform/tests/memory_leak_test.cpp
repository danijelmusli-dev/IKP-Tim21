#include "pmq/core_testing/broker_concurrency.hpp"
#include "pmq/platform/critical_section_lock.hpp"
#include "pmq/platform/win32.hpp"

#include <gtest/gtest.h>

#ifdef _DEBUG
#include <crtdbg.h>
#endif

namespace pmq::platform {
namespace {

using core_testing::BrokerRig;
using core_testing::WritersAndReaders;

// Pun životni ciklus: poruke prolaze kroz red i in-flight, a deo ostaje i u redu i u
// in-flight mapi kad se Broker uništi. Ništa se ne sme ostati na heap-u.
void runBrokerLifecycle() {
    {
        BrokerRig<CriticalSectionLock> rig;
        WritersAndReaders<CriticalSectionLock>(rig, 4, 200, 3).run();
    }
    BrokerRig<CriticalSectionLock> leftovers;
    for (int i = 0; i < 300; ++i) {
        leftovers.broker.send(static_cast<std::uint8_t>(i % 3), "ostatak " + std::to_string(i));
    }
    for (int i = 0; i < 100; ++i) {
        leftovers.broker.receive(7); // ostaje IN_FLIGHT, bez ACK-a
    }
}

#ifdef _DEBUG
TEST(MemoryLeaks, BrokerLifecycleLeavesNoHeapBlocks) {
    runBrokerLifecycle(); // zagrevanje: jednokratne alokacije CRT-a i GoogleTest-a
    _CrtMemState before;
    _CrtMemCheckpoint(&before);

    runBrokerLifecycle();

    _CrtMemState after;
    _CrtMemState difference;
    _CrtMemCheckpoint(&after);
    const int leaked = _CrtMemDifference(&difference, &before, &after);
    if (leaked != 0) {
        _CrtMemDumpStatistics(&difference);
    }
    EXPECT_EQ(leaked, 0);
}
#else
TEST(MemoryLeaks, BrokerLifecycleLeavesNoHeapBlocks) {
    GTEST_SKIP() << "_CrtMemCheckpoint postoji samo u Debug konfiguraciji";
}
#endif

} // namespace
} // namespace pmq::platform
