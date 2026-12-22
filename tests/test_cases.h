#pragma once

#include <string>
#include <vector>

namespace mpm::tests {

struct TestCaseResult {
    std::string testId;
    std::string description;
    std::string inputSummary;
    std::string expectedResult;
    std::string actualResult;
    bool passed = false;
};

std::vector<TestCaseResult> runAllTests();

} // namespace mpm::tests
