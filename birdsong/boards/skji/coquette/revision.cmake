# coquette board revisions cmake
# (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

set(BOARD_REVISIONS "nightingale" "mariposa")
if(NOT DEFINED BOARD_REVISION)
  set(BOARD_REVISION "nightingale")
else()
  if(NOT BOARD_REVISION IN_LIST BOARD_REVISIONS)
    message(FATAL_ERROR "${BOARD_REVISION} is not a valid revision for coquette. Accepted revisions: ${BOARD_REVISIONS}")
  endif() # (NOT BOARD_REVISION IN_LIST BOARD_REVISIONS)
endif() # (NOT DEFINED BOARD_REVISION)