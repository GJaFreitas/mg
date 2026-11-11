#!/bin/bash

meson compile -C build
cp build/mg mg.out
cp build/compile_commands.json compile_commands.json
