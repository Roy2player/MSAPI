CLANG_FORMAT ?= clang-format-18
MDL ?= mdl

FORMAT_TARGETS := format check-format check-clang-format check-markdown
.PHONY: $(FORMAT_TARGETS)

check-format: check-clang-format check-markdown

# Do not rewrite sources while another goal compiles or checks them.
ifneq ($(filter format,$(MAKECMDGOALS)),)
    .NOTPARALLEL:
endif

# Use the same files and style for in-place formatting and read-only checks.
format: private FORMAT_FLAGS := -i --Werror --verbose
check-clang-format: private FORMAT_FLAGS := --dry-run --Werror

format check-clang-format:
	find . -type d \( \
		-name .git -o -name .memories -o -name build -o -name _deps -o \
		-name node_modules -o -name logs -o -path './apps/*/data' \
	\) -prune -o -type f \( \
		-iname '*.cpp' -o -iname '*.h' -o -iname '*.hpp' -o -iname '*.inl' -o -iname '*.js' \
	\) -exec "$(CLANG_FORMAT)" --style=file:.clang-format $(FORMAT_FLAGS) {} +

# Check only tracked documentation. Propagate failures from both sides of the pipeline.
check-markdown: private SHELL := /bin/bash
check-markdown:
	set -o pipefail; \
	git ls-files -z -- '*.md' | xargs -0 -r "$(MDL)" --config .mdlrc