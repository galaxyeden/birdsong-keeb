# nice nano board revisions cmake
# (c) 2027 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

set(BOARD_REVISIONS "v2_uf2" "v2" "v1_uf2" "v1" "fake_uf2" "fake")
if(NOT DEFINED BOARD_REVISION)
  set(BOARD_REVISION "v2")
else()
  if(NOT BOARD_REVISION IN_LIST BOARD_REVISIONS)
    message(FATAL_ERROR "${BOARD_REVISION} is not a valid revision for Nice!Nano. Accepted revisions: ${BOARD_REVISIONS}")
  endif() # (NOT BOARD_REVISION IN_LIST BOARD_REVISIONS)
endif() # (NOT DEFINED BOARD_REVISION)