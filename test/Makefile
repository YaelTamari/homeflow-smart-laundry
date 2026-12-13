# Host-side test build. Usage: make -C test
FW       := ../firmware/HomeFlow
CXX      ?= g++
CXXFLAGS := -std=gnu++11 -Wall -I. -I$(FW) -include Arduino.h
SRCS     := test.cpp fakehal.cpp $(FW)/washer.cpp $(FW)/notifier.cpp $(FW)/ui.cpp $(FW)/console.cpp
BUILD    := build

.PHONY: test clean
test: $(BUILD)/run_tests
	./$(BUILD)/run_tests

$(BUILD)/sketch.cpp: $(FW)/HomeFlow.ino
	@mkdir -p $(BUILD)
	cp $< $@

$(BUILD)/run_tests: $(SRCS) $(BUILD)/sketch.cpp $(wildcard $(FW)/*.h) Arduino.h EEPROM.h
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS) $(BUILD)/sketch.cpp

clean:
	rm -rf $(BUILD)
