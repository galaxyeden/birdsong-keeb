# birdsong keeb
## keyboard firmware for birdsong controllers

This firmware is a keyboard firmware based on [ZMK Firmware](https://zmk.dev/), which is an open source ([MIT](LICENSE)) keyboard firmware built on the [Zephyr™ Project](https://www.zephyrproject.org/) Real Time Operating System (RTOS). ZMK's goal is to provide a modern, wireless, and powerful firmware free of licensing issues.

## caution!!! – birdsong-specific firmware

While based on ZMK, birdsong keeb has been renamed as it is heavily modified from upstream [ZMK](https://github.com/zmkfirmware/zmk) for use with birdsong devices. birdsong is a collaboration between eden ariel and ember ana to create new keyboards and custom MIDI controllers with our friends focused on hardware first and firmware secondary.

Currently this repository aims to follow upstream Zephyr closer as we're using newer MCUs in the existing two birdsong controllers (Nordic's nRF5340 and ST's STM32WBA65) than most ZMK keyboards have. For the STM32WBA65 especially, we needed to have recent bug fixes and new USB device stack support. However, this means this repository has _drifted dramatically from upstream ZMK_, so unless you need these features as well, you're far better-off building upstream ZMK for your keyboard!!!

We have also removed significant parts of ZMK that aren't required for our devices, and therefore this firmware _will not support_ features that are typical of ZMK keyboards. As this is a hard fork from ZMK, it is expected to drift further in both design and features with time, though we'd be happy to discuss learnings and how to backport anything of broader interest upstream!

## licensing

ZMK is MIT-licensed. We're licensing our firmware as EUPL-1.2, as it is a significant new work to support our devices and would appreciate credit for this where possible and to ensure this firmware can remain a community project. That said, if you want permission for anything we do here to be brought into ZMK, just ask! We also plan to PR fixes that we can to ZMK under the MIT license.
