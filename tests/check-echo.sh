#!/bin/sh
# Compile the shipped Step, including its real combat state and CanCut() predicate.
# Leave the Unreal project untouched and keep the test runnable without an SDK.
set -eu
cd "$(dirname "$0")/.."
binary=$(mktemp "${TMPDIR:-/tmp}/veilfall-echo.XXXXXXXX")
trap 'rm -f "$binary"' EXIT
trap 'exit 1' INT HUP TERM
{
    cat tests/fixtures.hpp
    sed -n '/^struct FSunTrial$/,/^};$/p' Source/Trial.h
    sed -n '/^struct FBellReturn$/,/^};$/p' Source/BellEcho.h
    sed -n '/^FBellReturn::EBeat FBellReturn::Step(/,/^}$/p' Source/BellEcho.cpp
    cat tests/echo.cpp
} | "${CXX:-c++}" -std=c++17 -Wall -Wextra -pedantic -x c++ - -o "$binary"
"$binary"
