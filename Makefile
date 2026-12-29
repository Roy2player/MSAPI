.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

include make/format.mk

# Standalone formatting does not need compiler detection or C++ dependency files.
REQUESTED_TARGETS := $(or $(MAKECMDGOALS),$(.DEFAULT_GOAL))
ifneq ($(filter-out $(FORMAT_TARGETS),$(REQUESTED_TARGETS)),)

include make/options.mk

LIBRARY := library/build/libMSAPI.so
ARCHIVE := library/build/libMSAPI.a
MANAGER := apps/manager/build/MSAPIManager

include make/tests.mk

ifneq ($(filter clean,$(MAKECMDGOALS)),)
    ifneq ($(words $(MAKECMDGOALS)),1)
        $(error Run make clean separately from build targets)
    endif
endif

.PHONY: all library apps manager
all: library apps tests
library: $(LIBRARY) $(ARCHIVE)
apps: manager
manager: $(MANAGER)

PROGRAMS := $(MANAGER) $(TESTS)
CACHED_LIBRARY := $(CACHE)/$(LIBRARY)
CACHED_ARCHIVE := $(CACHE)/$(ARCHIVE)
CACHED_PROGRAMS := $(addprefix $(CACHE)/,$(PROGRAMS))

LIBRARY_SOURCES := $(wildcard library/source/*/*.cpp)
PROGRAM_SOURCES := $(wildcard apps/*/source/*.cpp tests/*/*/source/*.cpp)

LIBRARY_OBJECTS := $(patsubst %.cpp,$(CACHE)/%.o,$(LIBRARY_SOURCES))
PROGRAM_OBJECTS := $(patsubst %.cpp,$(CACHE)/%.o,$(PROGRAM_SOURCES))
OBJECTS := $(LIBRARY_OBJECTS) $(PROGRAM_OBJECTS)

# Reuse the same objects for both library formats.
$(LIBRARY_OBJECTS): EXTRA_FLAGS := -fPIC -DMSAPI_EXPORTS

$(OBJECTS): $(CACHE)/%.o: %.cpp Makefile make/options.mk $(COMPILER)
	@mkdir -p $(@D)
	$(CXX) $(COMPILE_FLAGS) $(EXTRA_FLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

# Relink when a source file or an entire source directory is removed.
$(CACHED_LIBRARY): $(LIBRARY_OBJECTS) library/source/ $(wildcard library/source/*/)
	@mkdir -p $(@D)
	$(CXX) -shared -fPIC $(LINK_FLAGS) -Wl,-soname,libMSAPI.so \
		-o $@ $(filter %.o,$^) $(LDLIBS)

# Use the selected compiler's plugin for LTO objects, even when the system GCC is a different version.
# Recreate the archive so removed sources cannot leave stale members.
$(CACHED_ARCHIVE): $(LIBRARY_OBJECTS) library/source/ $(wildcard library/source/*/)
	@mkdir -p $(@D)
	$(RM) $@
	$(AR) --plugin "$(shell $(CXX) -print-prog-name=liblto_plugin.so)" rcs $@ $(filter %.o,$^)

# Second expansion makes $(@D) available when selecting each program's prerequisites.
.SECONDEXPANSION:
PROGRAM_BUILD_DIR = $(patsubst $(CACHE)/%,%,$(@D))
PROGRAM_SOURCE_DIR = $(patsubst %/build,%/source,$(PROGRAM_BUILD_DIR))
PROGRAM_INPUTS = $(filter $(CACHE)/$(PROGRAM_SOURCE_DIR)/%.o,$(PROGRAM_OBJECTS))

# Link MSAPI and the program into one image so exceptions use one copy of the static GCC unwinder.
$(CACHED_PROGRAMS): $$(PROGRAM_INPUTS) $(CACHED_ARCHIVE) $$(PROGRAM_SOURCE_DIR)
	@mkdir -p $(@D)
	$(CXX) $(LINK_FLAGS) $(EXECUTABLE_FLAGS) -o $@ $(filter %.o %.a,$^) $(LDLIBS)

# Hard links preserve /proc/self/exe paths used to find logs, data and web assets.
# Publish the selected profile even when an existing output has a newer timestamp.
.PHONY: FORCE
$(LIBRARY) $(ARCHIVE) $(PROGRAMS): %: $(CACHE)/% FORCE
	@[ "$<" -ef "$@" ] || { \
		mkdir -p "$(@D)" && ln -f "$<" "$@"; \
	}

.PHONY: clean
clean:
	$(RM) $(LIBRARY) $(ARCHIVE) $(PROGRAMS)
	$(RM) -r build/Fast build/Debug build/Release

endif