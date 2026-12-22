#include "test_cases.h"

#include <iomanip>
#include <iostream>
#include <string>

int main() {
    auto results = mpm::tests::runAllTests();

    std::cout << "========================================================================================================================\n";
    std::cout << "  MANUFACTURING PRODUCTION MONITORING SYSTEM - AUTOMATED TEST REPORT\n";
    std::cout << "========================================================================================================================\n";
    std::cout << std::left
              << std::setw(8) << "TestID"
              << std::setw(44) << "Description"
              << std::setw(32) << "Expected"
              << std::setw(40) << "Actual"
              << std::setw(8) << "Status"
              << '\n';
    std::cout << std::string(132, '-') << '\n';

    int passedCount = 0;
    for (const auto& r : results) {
        if (r.passed) {
            passedCount++;
        }
        std::cout << std::left
                  << std::setw(8) << r.testId
                  << std::setw(44) << r.description.substr(0, 42)
                  << std::setw(32) << r.expectedResult.substr(0, 30)
                  << std::setw(40) << r.actualResult.substr(0, 38)
                  << std::setw(8) << (r.passed ? "PASS" : "FAIL")
                  << '\n';
    }

    std::cout << std::string(132, '-') << '\n';
    std::cout << "  Summary: " << passedCount << " / " << results.size() << " tests passed.\n";
    std::cout << "========================================================================================================================\n";

    return (passedCount == static_cast<int>(results.size())) ? 0 : 1;
}
