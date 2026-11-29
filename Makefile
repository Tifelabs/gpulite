CXX      := clang++
OBJCXX   := clang++
# -MMD -MP: generate header dependency files so editing a .hpp rebuilds
# everything that includes it (stale objects caused confusing build errors).
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc -MMD -MP
MMFLAGS  := -std=c++17 -O2 -Wall -Wextra -Isrc -MMD -MP -fobjc-arc
LDFLAGS  := -framework Metal -framework Foundation -framework IOKit -framework CoreFoundation

TARGET   := gpulite
BUILDDIR := build/obj

# Sources are discovered automatically: new files under src/<dir>/ are picked up.
CPP_SRCS := main.cpp $(wildcard src/*/*.cpp)
MM_SRCS  := $(wildcard src/*/*.mm)

OBJS := $(patsubst %.cpp,$(BUILDDIR)/%.o,$(CPP_SRCS)) \
        $(patsubst %.mm,$(BUILDDIR)/%.o,$(MM_SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "  LINK     $@"
	@$(OBJCXX) $(OBJS) $(LDFLAGS) -o $@
	@echo "  DONE     ./$@"

$(BUILDDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "  CXX      $<"
	@$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILDDIR)/%.o: %.mm
	@mkdir -p $(dir $@)
	@echo "  OBJCXX   $<"
	@$(OBJCXX) $(MMFLAGS) -c $< -o $@

clean:
	@rm -rf $(BUILDDIR) $(TARGET)
	@echo "  CLEAN    done"

rebuild: clean all

-include $(DEPS)
