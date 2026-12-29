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

if [ -z "${BIRDSONG_BUILDER_BOARD}" ]
then
    printf "which board do you want to build? "
    read -r BIRDSONG_BUILDER_BOARD
fi # [ -z "${BIRDSONG_BUILDER_BOARD}" ]

# if no shield is used, none can be set as an env var to skip the question
if [ "$BIRDSONG_BUILDER_SHIELD" = "none" ]
then
    BIRDSONG_BUILDER_SHIELD=
elif [ -z "${BIRDSONG_BUILDER_SHIELD}" ]
then
    printf "which shield do you want to build, if any? "
    read -r BIRDSONG_BUILDER_SHIELD
fi # ["$BIRDSONG_BUILDER_SHIELD" = "none"]

# if no keymap is used, none can be set as an env var to skip the question
if [ "$BIRDSONG_BUILDER_KEYMAP" = "none" ]
then
    BIRDSONG_BUILDER_KEYMAP=
elif [ -z "${BIRDSONG_BUILDER_KEYMAP}" ]
then
    printf "do you have a custom keymap? if so, enter the path: "
    read -r BIRDSONG_BUILDER_KEYMAP
fi # ["$BIRDSONG_BUILDER_KEYMAP" = "none"]

if [ -z "${BIRDSONG_BUILDER_SIGNING_KEY}" ]
then
    printf "enter the signing key path: "
    read -r BIRDSONG_BUILDER_SIGNING_KEY
fi # [ -z "${BIRDSONG_BUILDER_SHIELD}" ]

printf 'building:          %s\n\n' "$BIRDSONG_BUILDER_BOARD"
printf 'using shield:      %s\n\n' "$BIRDSONG_BUILDER_SHIELD"
if [ -n "${BIRDSONG_BUILDER_KEYMAP}" ]
then
    printf 'using keymap path: %s\n\n' "$BIRDSONG_BUILDER_KEYMAP"
    keymap_cmd= -Dbirdsong_KEYMAP_FILE=\"$BIRDSONG_BUILDER_KEYMAP\"
fi # [ -n "${BIRDSONG_BUILDER_KEYMAP}" ]
printf 'using signing key: %s\n\n' "$BIRDSONG_BUILDER_SIGNING_KEY"

# some boards/shields need a bootloader snippet, detect and add these
if [ "$BIRDSONG_BUILDER_SHIELD" = "faygele_gachlilit" ]
then
    bootloader_snippet=gachlilit5787-button0
fi # ["$BIRDSONG_BUILDER_SHIELD" = "faygele_gachlilit"]

# start setting up the build environment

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

set_color FF BA EB
printf '\nbuilding birdsong keeb firmware\n'
reset_color

west build \
--build-dir $(pwd)/build \
$(pwd)/birdsong/ \
--pristine --board $BIRDSONG_BUILDER_BOARD \
--sysbuild -- \
-DSB_CONFIG_BOOTLOADER_MCUBOOT=y \
-Dbirdsong_SHIELD=$BIRDSONG_BUILDER_SHIELD $keymap_cmd\
-Dmcuboot_SNIPPET=$bootloader_snippet \
-DSB_CONFIG_BOOT_SIGNATURE_KEY_FILE=\'\"$BIRDSONG_BUILDER_SIGNING_KEY\"\'
