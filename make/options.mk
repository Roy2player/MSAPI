MSAPI_BUILD_PROFILE ?= Debug
MSAPI_ALWAYS_INLINE ?= AUTO
MSAPI_DEBUG_VAR_TRACKING ?= YES

ifneq ($(strip $(MSAPI_GCC)),)
    CXX := $(MSAPI_GCC)
else ifeq ($(origin CXX),default)
    CXX := g++-16
endif

# Quote one shell argument, including any embedded single quotes.
ShellQuote = '$(subst ','"'"',$(1))'

# Reject empty or multi-word values by leaving them unmatched.
NormalizeOption = $(if $(filter 1,$(words $(1))),$(shell \
    printf '%s' $(call ShellQuote,$(1)) | tr '[:lower:]' '[:upper:]'))
TRUE_VALUES := YES ON TRUE 1
FALSE_VALUES := NO OFF FALSE 0

WARNINGS := \
    -Wall -Wno-unknown-pragmas -Wextra -Wpedantic \
    -Wcast-align -Wcast-qual -Wconversion \
    -Wctor-dtor-privacy -Wenum-compare -Wfloat-equal \
    -Wnon-virtual-dtor -Wold-style-cast -Woverloaded-virtual \
    -Wredundant-decls -Wsign-conversion -Wsign-promo \
    -Werror -fmax-errors=20

# Profile defaults apply to the library, applications and tests.
ifeq ($(MSAPI_BUILD_PROFILE),Fast)
    PROFILE_INLINE := 0
    PROFILE_FLAGS := -O0 -g0 -fno-lto
    PROFILE_LINK_FLAGS := -fno-lto
else ifeq ($(MSAPI_BUILD_PROFILE),Debug)
    PROFILE_INLINE := 1
    SANITIZERS := \
        -fsanitize=address,leak,undefined,integer-divide-by-zero,float-divide-by-zero,float-cast-overflow \
        -fno-sanitize-recover=all

    PROFILE_FLAGS := -Og -g3 -v -fno-omit-frame-pointer -D_GLIBCXX_ASSERTIONS $(SANITIZERS)
    PROFILE_LINK_FLAGS := -g $(SANITIZERS)

    # GCC enables assignment tracking with -Og -g3. Skip the costly pass for large functions
    # when requested, keeping ordinary variable tracking and all sanitizers enabled.
    TRACKING_OPTION := $(call NormalizeOption,$(MSAPI_DEBUG_VAR_TRACKING))
    ifneq ($(filter $(FALSE_VALUES),$(TRACKING_OPTION)),)
        PROFILE_FLAGS += -fno-var-tracking-assignments
    else ifeq ($(filter $(TRUE_VALUES),$(TRACKING_OPTION)),)
        $(error MSAPI_DEBUG_VAR_TRACKING must be a boolean (YES/NO))
    endif
else ifeq ($(MSAPI_BUILD_PROFILE),Release)
    PROFILE_INLINE := 1
    # TODO: Find a way to build with -Ofast
    PROFILE_FLAGS := \
        -O3 -DNDEBUG -march=native -flto=auto \
        -funroll-loops -finline-functions -fomit-frame-pointer
    PROFILE_LINK_FLAGS := -O3 -DNDEBUG -flto=auto
    EXECUTABLE_FLAGS := -static
else
    $(error MSAPI_BUILD_PROFILE must be Fast, Debug or Release)
endif

# Resolve the override once so every translation unit uses the same macro value.
INLINE_OPTION := $(call NormalizeOption,$(MSAPI_ALWAYS_INLINE))

ifeq ($(INLINE_OPTION),AUTO)
    ALWAYS_INLINE := $(PROFILE_INLINE)
else ifneq ($(filter $(TRUE_VALUES),$(INLINE_OPTION)),)
    ALWAYS_INLINE := 1
else ifneq ($(filter $(FALSE_VALUES),$(INLINE_OPTION)),)
    ALWAYS_INLINE := 0
else
    $(error MSAPI_ALWAYS_INLINE must be AUTO or a boolean (YES/NO))
endif

COMPILE_FLAGS := $(CPPFLAGS) -DMSAPI_ALWAYS_INLINE=$(ALWAYS_INLINE) \
    $(WARNINGS) -std=c++26 -fconcepts-diagnostics-depth=2 -fdiagnostics-color=always \
    -freflection $(PROFILE_FLAGS) $(CXXFLAGS)
LINK_FLAGS := -static-libstdc++ -static-libgcc $(PROFILE_LINK_FLAGS) -Werror $(LDFLAGS)

# Make tracks file timestamps, so use a separate cache for each compiler and flag combination.
COMPILER := $(shell command -v $(firstword $(CXX)))
COMPILER_VERSION := $(shell $(CXX) --version | head -n 1)
CONFIG := $(CXX) $(COMPILER) $(COMPILER_VERSION) $(COMPILE_FLAGS) $(LINK_FLAGS) $(EXECUTABLE_FLAGS) $(LDLIBS)
CONFIG_ID := $(shell \
    printf '%s' $(call ShellQuote,$(CONFIG)) | sha256sum | cut -c1-16)

CACHE := build/$(MSAPI_BUILD_PROFILE)/$(CONFIG_ID)