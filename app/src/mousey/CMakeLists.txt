# birdsong keyboard firmware application
# 
# Based on ZMK, which was released under the MIT license
# and can be found at https://github.com/zmkfirmware/zmk
# ZMK is Copyright (c) The ZMK Contributors
#
# Copyright (c) 2026 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_INPUT_LISTENER app PRIVATE input_listener.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_PROCESSOR_TRANSFORM app PRIVATE input_processor_transform.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_PROCESSOR_SCALER app PRIVATE input_processor_scaler.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_PROCESSOR_TEMP_LAYER app PRIVATE input_processor_temp_layer.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_PROCESSOR_CODE_MAPPER app PRIVATE input_processor_code_mapper.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_PROCESSOR_BEHAVIORS app PRIVATE input_processor_behaviors.c)
target_sources_ifdef(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING app PRIVATE resolution_multipliers.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_SPLIT app PRIVATE input_split.c)
