CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

CORE_SRCS = \
	src/Validation.cpp \
	src/ProductionManager.cpp \
	src/SearchAlgorithms.cpp \
	src/SortingAlgorithms.cpp \
	src/ReportGenerator.cpp \
	src/Benchmark.cpp

APP_BIN = production_monitor
TEST_BIN = test_runner

all: $(APP_BIN) $(TEST_BIN)

$(APP_BIN): src/main.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(TEST_BIN): tests/test_main.cpp tests/test_cases.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $^

test: $(APP_BIN) $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(APP_BIN) $(TEST_BIN)

.PHONY: all test clean
