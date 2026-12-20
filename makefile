CXX = g++
CXXFLAGS = -std=c++20 -O2 -Iinclude -Itests -I/opt/homebrew/include -I/usr/local/include
LDFLAGS = -L/opt/homebrew/lib -L/usr/local/lib -lgtest -lgtest_main -pthread

ALL_TESTS = $(wildcard tests/*.cpp)
LOAD_TESTS = $(wildcard tests/*LOAD*.cpp)
UNIT_TESTS = $(filter-out $(LOAD_TESTS), $(ALL_TESTS))

QT_FLAGS = $(shell pkg-config --cflags Qt6Widgets)
QT_LIBS = $(shell pkg-config --libs Qt6Widgets)

.PHONY: main qt test load_test all_test plot clean

main:
	$(CXX) $(CXXFLAGS) src/main.cpp -o main_bin
	./main_bin

qt:
	$(CXX) -std=c++20 -O2 -Iinclude $(QT_FLAGS) -DLAB_ROOT=\"$(CURDIR)\" qt_graph/main.cpp qt_graph/GraphWindow.cpp -o qt_bin $(QT_LIBS)
	./qt_bin

test:
	$(CXX) $(CXXFLAGS) $(UNIT_TESTS) -o test_bin $(LDFLAGS)
	./test_bin

load_test:
	$(CXX) $(CXXFLAGS) $(LOAD_TESTS) -o load_test_bin $(LDFLAGS)
	./load_test_bin

all_test:
	$(CXX) $(CXXFLAGS) $(ALL_TESTS) -o all_test_bin $(LDFLAGS)
	./all_test_bin

plot:
	if [ ! -f benchmark.csv ]; then $(MAKE) load_test; fi
	python3 scripts/plot.py

clean:
	rm -f main_bin qt_bin test_bin load_test_bin all_test_bin benchmark.csv
	find . -type d -name "*.dSYM" -exec rm -rf {} +
