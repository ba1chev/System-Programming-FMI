CXX ?= g++
TARGET := main
SRC := main.cpp

UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

ARCH_FLAGS :=
ifeq ($(UNAME_S),Darwin)
ifeq ($(UNAME_M),arm64)
ARCH_FLAGS += -arch x86_64
endif
endif

CXXFLAGS ?= -std=c++20 -O3 -mavx2 -mfma -Wall -Wextra -Wpedantic $(ARCH_FLAGS)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)
