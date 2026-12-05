#include "pmq/domain/ordering_key.hpp"

#include <gtest/gtest.h>

namespace pmq::domain {
namespace {

TEST(OrderingKey, HigherPriorityComesFirst) {
    const OrderingKey high{Priority::High, 100, 9};
    const OrderingKey medium{Priority::Medium, 1, 1};
    const OrderingKey low{Priority::Low, 1, 1};

    EXPECT_TRUE(high.precedes(medium));
    EXPECT_TRUE(medium.precedes(low));
    EXPECT_FALSE(low.precedes(high));
}

TEST(OrderingKey, SamePriorityEarlierSentAtComesFirst) {
    const OrderingKey earlier{Priority::High, 10, 9};
    const OrderingKey later{Priority::High, 20, 1};

    EXPECT_TRUE(earlier.precedes(later));
    EXPECT_FALSE(later.precedes(earlier));
}

TEST(OrderingKey, SamePriorityAndSentAtLowerSeqComesFirst) {
    const OrderingKey first{Priority::Medium, 10, 1};
    const OrderingKey second{Priority::Medium, 10, 2};

    EXPECT_TRUE(first.precedes(second));
    EXPECT_FALSE(second.precedes(first));
}

TEST(OrderingKey, EqualKeysDoNotPrecedeEachOther) {
    const OrderingKey key{Priority::Low, 5, 5};

    EXPECT_FALSE(key.precedes(key));
}

} // namespace
} // namespace pmq::domain
