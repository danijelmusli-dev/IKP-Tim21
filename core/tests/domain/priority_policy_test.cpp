#include "pmq/domain/priority_policy.hpp"

#include <gtest/gtest.h>

namespace pmq::domain {
namespace {

TEST(PriorityPolicy, ParsesValidRawValues) {
    EXPECT_EQ(PriorityPolicy::parse(0), Priority::Low);
    EXPECT_EQ(PriorityPolicy::parse(1), Priority::Medium);
    EXPECT_EQ(PriorityPolicy::parse(2), Priority::High);
}

TEST(PriorityPolicy, NotSpecifiedDefaultsToLow) {
    EXPECT_EQ(PriorityPolicy::parse(PriorityPolicy::kNotSpecified), Priority::Low);
    EXPECT_EQ(PriorityPolicy::parse(255), Priority::Low);
}

TEST(PriorityPolicy, OutOfRangeIsInvalidPriority) {
    EXPECT_FALSE(PriorityPolicy::parse(7).has_value());
    EXPECT_FALSE(PriorityPolicy::parse(3).has_value());
    EXPECT_FALSE(PriorityPolicy::parse(254).has_value());
}

} // namespace
} // namespace pmq::domain
