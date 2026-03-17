CXX ?= g++
SRC := main.cpp
ISA ?= avx2
TARGET := main-$(ISA)

UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

ARCH_FLAGS :=
ifeq ($(UNAME_S),Darwin)
ifeq ($(UNAME_M),arm64)
ARCH_FLAGS += -arch x86_64
endif
endif

BASE_CXXFLAGS := -std=c++20 -O3 -Wall -Wextra -Wpedantic $(ARCH_FLAGS)

ifeq ($(ISA),avx512)
ISA_FLAGS := -mavx512f -mavx512vl -mavx512bw -mavx512dq -mfma
else ifeq ($(ISA),native)
ISA_FLAGS := -march=native
else
ISA_FLAGS := -mavx2 -mfma
endif

CXXFLAGS ?= $(BASE_CXXFLAGS) $(ISA_FLAGS)

.PHONY: all run run-avx2 run-avx512 clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: all
	./$(TARGET)

run-avx2:
	$(MAKE) run ISA=avx2

run-avx512:
	$(MAKE) run ISA=avx512

clean:
	rm -f main-avx2 main-avx512 main-native
