#!/bin/bash

source "$(dirname -- "${BASH_SOURCE[0]}")/helper.sh" || exit 1

if (( $# == 0 )); then
    RunMake apps
else
    apps=(manager)
    SelectAppsToBuild 'apps[@]' "$@"
    # Excluding every application still builds the shared library.
    RunMake "${BUILD_APPS[@]:-library}"
fi