CXX = clang++
CXXFLAGS = -Wall -Wextra
LDLIBS = -lSDL3

TARGET = main
SRC = $(wildcard ./src/*.cpp)

.PHONY: run clean

$(TARGET): $(SRC)
	mkdir -p ./build/
	$(CXX) $(CXXFLAGS) $(SRC) -o ./build/$(TARGET) $(LDLIBS)

run: $(TARGET)
	./build/$(TARGET)

clean: $(TARGET)
	rm ./build/*
