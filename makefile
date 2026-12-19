CXX = g++
CXXFLAGS = -std=c++20 -O2 -Iinclude -Itests -I/opt/homebrew/include -I/usr/local/include
LDFLAGS = -L/opt/homebrew/lib -L/usr/local/lib -lgtest -lgtest_main -pthread

TESTS = $(wildcard tests/*.cpp)

.PHONY: laba3 test clean

laba3:
	$(CXX) $(CXXFLAGS) src/main.cpp -o laba3_bin
	./laba3_bin

test:
	$(CXX) $(CXXFLAGS) $(TESTS) -o test_bin $(LDFLAGS)
	./test_bin

clean:
	rm -f laba3_bin test_bin
	find . -type d -name "*.dSYM" -exec rm -rf {} +
