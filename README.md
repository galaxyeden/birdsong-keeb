# birdsong keyboard firmware (working name)
## based on Zephyr™ Mechanical Keyboard (ZMK) Firmware

This firmware is a keyboard firmware based on [ZMK Firmware](https://zmk.dev/), which is an open source ([MIT](LICENSE)) keyboard firmware built on the [Zephyr™ Project](https://www.zephyrproject.org/) Real Time Operating System (RTOS). ZMK's goal is to provide a modern, wireless, and powerful firmware free of licensing issues.

## caution!!! – birdsong-specific fork

It has been heavily modified from upstream [ZMK](https://github.com/zmkfirmware/zmk) for use with [birdsong devices](https://github.com/galaxyeden/birdsong-devices). birdsong is a collaboration between eden ariel and ember ana to create new keyboards and custom MIDI controllers with our friends focused on hardware first and firmware secondary.

Currently this repository aims to follow upstream Zephyr closer as we're using newer MCUs in the existing two birdsong controllers (Nordic's nRF5340 and ST's STM32WBA65) than most ZMK keyboards have. For the STM32WBA65 especially, we needed to have recent bug fixes and new USB device stack support. However, this means this repository has _drifted dramatically from upstream ZMK_, so unless you need these features as well, you're far better-off building upstream ZMK for your keyboard!!!

I also plan to remove significant parts of ZMK from here as they won't work as expected anyway in this fork.

## licensing

ZMK is MIT-licensed. I'm licensing my modifications as EUPL-1.2, as I'm creating significant new work to support our devices and would appreciate credit for this where possible. That said, I'm happy to grant permission for anything I do to be brought into ZMK and I plan to PR fixes that I can to ZMK under the MIT license. Just ask me if you want to use any of my code under another license and I'll likely say yes as long as it has some open-source/maker community benefit.
