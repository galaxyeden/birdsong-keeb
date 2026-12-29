#!/bin/sh
# birdsong keyboard build script
# (c)2026 eden ariel and ember ana
#
# SPDX-License-Identifier: EUPL-1.2

set_color() {
  printf '\e[38;2;%d;%d;%dm' "0x$1" "0x$2" "0x$3"
}

reset_color() {
  printf '\e[0m'
}

set_color FF 70 CE
printf '\n🐦🦚🦜birdsong keeb builder🦩🦉🕊️\n'
set_color FF CE 80
printf '©2026 the birdsong team\n\n'
reset_color

if test -e .venv/bin/activate
then
    source .venv/bin/activate
    printf 'venv activated\n\n'
else
    printf 'venv not available, creating venv\n\n'
    python3 -m venv .venv
fi # test -e .venv/bin/activate

set_color FF FF 86
printf 'upgrading pip\n\n'
reset_color
pip install -U pip

set_color 64 DE FF

if command -v west > /dev/null
    then
        printf '\nupgrading west\n\n'
        pip install -U west
    else
        printf '\ninstalling west\n\n'
        pip install west
fi # command -v west
reset_color

set_color CA 86 DE
if test -d .west
    then
        printf '\nupdating Zephyr build environment\n\n'
    else
        printf '\n\ninstalling Zephyr build environment\n\n'
        west init -l birdsong/
fi # test -d .west
reset_color

west update
west packages pip --install
west zephyr-export
west blobs fetch hal_stm32
