#!/usr/bin/env python3
# stm32wba65 crystal test – check crystal drift over swd using the system
# clock as a calibration source – this should be very accurate, for example
# synced with chrony and running for some time to allow offset to be calculated
# as accurately as possible. for 32.768 KHz LSE and 32 MHz HSE crystals.
#
# you'll need to have chrony, pyocd, and termcolor installed, then run xtal_test.py
#
# if you can accept the system risk, looping `chronyc makestep` in the background every few
# seconds prevents chrony from adding slew to the kernel during the test, preventing monotonic
# time from changing, and you can use the residual frequency to guess impact of system error
#
# I've also added the following directives to my `chrony.conf`:
# corrtimeratio 10
# maxslewrate 1
#
# these prioritize accurate kernel frequency at the expense of slower time corrections
#
# flags:
# --time – duration in seconds
# --hsetrim 0x(0-63) sets HSE trim value for measurement
# --lsetrim (int 0-3) sets LSE trim value for measurement
# --lsedrv (int 1-3) sets drive capability for measurement
#
# tested with birdsong faygele and an stlink-v3pwr
#
# (c) 2027 eden ariel
# SPDX-License-Identifier: EUPL-1.2 

import argparse
import contextlib
import csv
import math
import subprocess
import sys
import time

from matplotlib import colors
from termcolor import attrs, bg, fg, italic, reset
from pyocd.core.helpers import ConnectHelper

LSE_HZ = 32768
HSE_HZ = 32_000_000
WRAP = 1 << 32
RCC = 0x46020C00
RCC_APB1ENR1 = RCC + 0x09C
RCC_APB1SMENR1 = RCC + 0x0C4
RCC_CFGR1 = RCC + 0x01C
RCC_CFGR2 = RCC + 0x020
RCC_ECSCR1 = RCC + 0x210
TRIM_SHIFT = 16
TRIM_MASK = 0x3F << TRIM_SHIFT
TIM2 = 0x40000000
TIM2_CR1 = TIM2 + 0x00
TIM2_EGR = TIM2 + 0x14
TIM2_CNT = TIM2 + 0x24
TIM2_PSC = TIM2 + 0x28
TIM2_ARR = TIM2 + 0x2C
TIM2_SR = TIM2 + 0x10
DBGMCU_SCR = 0xE0044004
DBGMCU_APB1LFZR = 0xE0044008
DBG_STOP_STANDBY = 0x6
DBG_WATCHDOGS = (1 << 11) | (1 << 12)
RCC_CCIPR3 = RCC + 0x0E8
RCC_BDCR1 = RCC + 0x0F0
RCC_APB7ENR = RCC + 0x0A8
PWR_DBPR = 0x46020828
LPTIM1 = 0x46004400
LPTIM1_ISR = LPTIM1
LPTIM1_ICR = LPTIM1 + 0x04
LPTIM1_DIER = LPTIM1 + 0x08
LPTIM1_CFGR = LPTIM1 + 0x0C
LPTIM1_CR = LPTIM1 + 0x10
LPTIM1_ARR = LPTIM1 + 0x18
LPTIM1_CNT = LPTIM1 + 0x1C
DBGMCU_APB7FZR = 0xE0044024
DBG_LPTIM1 = 1 << 17
LSETRIM_MASK = 3 << 13
LSEDRV_MASK = 3 << 3

def hexcolor(hexstr):
  rgb = tuple(int(hexstr[i:i + 6 // 3], 16) for i in range(0, 6, 6 // 3))
  return fg.rgb(rgb[0], rgb[1], rgb[2])

def print_chrony_data():
    print(f"{hexcolor("FF70BA")}  system clock data from chrony:{reset}")
    result = subprocess.run(
        ["chronyc", "-n", "-c", "tracking"],
        check=True, capture_output=True, text=True, timeout=5,
    )
    fields = next(csv.reader([result.stdout.strip()]))
    if len(fields) != 14 or fields[13] == "Not synchronised":
        raise RuntimeError("chrony failed")
    print(f"{hexcolor("7070FF")}    stratum:       {reset}{float(fields[2]):.0f}")
    print(f"{hexcolor("7070FF")}    timestamp:     {reset}{float(fields[3]):.0f}")
    print(f"{hexcolor("7070FF")}    frequency:     {reset}{float(fields[7])} ppm")
    print(f"{hexcolor("7070FF")}    residual freq: {reset}{float(fields[8])} ppm")
    print(f"{hexcolor("7070FF")}    skew:          {reset}{float(fields[9])} ppm\n")
    return

print(f"\n       	                      {hexcolor("4200FF")}──────────────────────────")
print(f"\n                      ✨💎🔮{hexcolor("CE86FF")}stm32wba65 crystal test script{reset}🔮💎✨")
print(f"                                    {hexcolor("FF86DE")}by eden ariel{reset}")
print(f"\n	                      {hexcolor("4200FF")}──────────────────────────\n")
print(f"{hexcolor("FFBE70")}this script provides a rough verification of the stm32wba65\'s crystal trimming")
print(f"{hexcolor("FFBE70")}by comparing the crystals to each other and to your host's clock{reset}\n")
print(f"  {hexcolor("FF7070")}!!!before starting, please ensure your system clock frequency is as accurate as possible!!!{reset}\n")
print_chrony_data()
print(f"  {hexcolor("FFABCE")}you can also override some programmed values while testing:")
print(f"    {hexcolor("CEA0EF")}--time{reset}     – sets duration in seconds")
print(f"    {hexcolor("CEA0EF")}--hsetrim{reset}  – sets {hexcolor("42FF54")}HSETRIM{reset} value from 0x0 to 0x63")
print(f"    {hexcolor("CEA0EF")}--lsetrim{reset}  – sets {hexcolor("42FF54")}LSETRIM{reset} value from 0 to 3")
print(f"    {hexcolor("CEA0EF")}--lsedrv{reset}   – sets {hexcolor("42FF54")}LSEDRV{reset} value from 1 to 3\n")

def start_counter(target):
    for register in (RCC_APB1ENR1, RCC_APB1SMENR1):
        target.write32(register, target.read32(register) | 1)
    target.write32(TIM2_PSC, 0)
    target.write32(TIM2_ARR, WRAP - 1)
    target.write32(TIM2_EGR, 1)
    target.write32(TIM2_CR1, target.read32(TIM2_CR1) | 1)

def run_until_hse(target):
    target.resume()
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if target.read32(RCC_CFGR1) & 0xC == 0x8:
            target.halt()
            check_clock(target)
            return
        time.sleep(0.01)
    target.halt()
    raise RuntimeError("firmware did not get its clocks ready within 10 seconds")

def get_chip_id(target):
    w0, w1 = target.read_memory_block32(0x0BFA0A00, 2)
    chip_id = f"{w1 >> 8:06x}{w1 & 0xff:02x}{w0:08x}"
    return chip_id

@contextlib.contextmanager
def error_logger(description):
    original = sys.exc_info()[1]
    try:
        yield
    except Exception as error:
        if original is None:
            raise
        print(f"{description}: {error}, original error: {original}", file=sys.stderr)

@contextlib.contextmanager
def halted_target(frequency):
    session = ConnectHelper.session_with_chosen_probe(
        target_override="cortex_m", connect_mode="under-reset", frequency=frequency
    )
    if session is None:
        sys.exit("no debug probe found")
    with session:
        target = session.target
        debug_scr = target.read32(DBGMCU_SCR)
        debug_freeze = target.read32(DBGMCU_APB1LFZR)
        timer_state = None
        try:
            target.write32(DBGMCU_SCR, debug_scr | DBG_STOP_STANDBY)
            target.write32(DBGMCU_APB1LFZR, (debug_freeze | DBG_WATCHDOGS) & ~1)
            run_until_hse(target)
            target.write32(DBGMCU_APB1LFZR, (debug_freeze | DBG_WATCHDOGS) & ~1)
            if target.read32(TIM2_CR1) & 1:
                raise RuntimeError("TIM2 already running, firmware must not use TIM2")
            registers = (
                RCC_APB1ENR1, RCC_APB1SMENR1, TIM2_CR1, TIM2_PSC,
                TIM2_ARR, TIM2_CNT, TIM2_SR,
            )
            timer_state = {register: target.read32(register) for register in registers}
            start_counter(target)
            yield target
        finally:
            with error_logger("failed to restore target state"):
                target.halt()
                if timer_state is not None:
                    target.write32(TIM2_CR1, timer_state[TIM2_CR1])
                    target.write32(TIM2_PSC, timer_state[TIM2_PSC])
                    target.write32(TIM2_ARR, timer_state[TIM2_ARR])
                    target.write32(TIM2_EGR, 1)
                    for register in (
                        TIM2_CNT, TIM2_SR, RCC_APB1SMENR1, RCC_APB1ENR1,
                    ):
                        target.write32(register, timer_state[register])
                target.write32(DBGMCU_APB1LFZR, debug_freeze)
                target.write32(DBGMCU_SCR, debug_scr)
                target.resume()

def set_trim(target, trim):
    value = target.read32(RCC_ECSCR1) & ~TRIM_MASK
    target.write32(RCC_ECSCR1, value | trim << TRIM_SHIFT)
    actual = (target.read32(RCC_ECSCR1) & TRIM_MASK) >> TRIM_SHIFT
    if actual != trim:
        raise RuntimeError(
            f"HSETRIM changed or write failed: expected {trim}, read {actual}"
        )

def check_clock(target):
    if target.read32(RCC_CFGR1) & 0xC != 0x8:
        raise RuntimeError("SYSCLK is not HSE; cannot assume TIM2 runs at 32 MHz")
    if target.read32(RCC_CFGR2) & 0x77:
        raise RuntimeError("AHB/APB1 prescalers are not /1")

def slope_and_error(x, y):
    n = len(x)
    mx = sum(x) / n
    my = sum(y) / n
    sxx = sum((a - mx) ** 2 for a in x)
    slope = sum((a - mx) * (b - my) for a, b in zip(x, y)) / sxx
    residual = sum((b - my - slope * (a - mx)) ** 2 for a, b in zip(x, y))
    return slope, math.sqrt(residual / max(n - 2, 1) / sxx)

def wait_bits(target, register, mask, timeout, description, expected=None):
    expected = mask if expected is None else expected
    deadline = time.monotonic() + timeout
    while target.read32(register) & mask != expected:
        if time.monotonic() >= deadline:
            raise RuntimeError(f"timed out waiting for {description}")
        time.sleep(0.01)

def configure_lse(target, bdcr):
    current = target.read32(RCC_BDCR1)
    if (current ^ bdcr) & (LSETRIM_MASK | LSEDRV_MASK):
        current &= ~0x81
        target.write32(RCC_BDCR1, current)
        wait_bits(target, RCC_BDCR1, 0x802, 10, "LSE shutdown", expected=0)
    target.write32(RCC_BDCR1, (bdcr & ~0x80) | (current & bdcr & 0x80))
    wait_bits(
        target, RCC_BDCR1, 2, 10, "LSE startup/shutdown",
        expected=2 if bdcr & 1 else 0,
    )
    target.write32(RCC_BDCR1, bdcr)
    wait_bits(
        target, RCC_BDCR1, 0x800, 1, "LSE clock propagation",
        expected=0x800 if bdcr & 0x80 else 0,
    )
    if (target.read32(RCC_BDCR1) ^ bdcr) & (LSETRIM_MASK | LSEDRV_MASK):
        raise RuntimeError("LSETRIM or LSEDRV write failed")

@contextlib.contextmanager
def lse_counter(target, lsetrim=None, lsedrv=None):
    registers = (RCC_APB7ENR, RCC_CCIPR3, RCC_BDCR1, PWR_DBPR, DBGMCU_APB7FZR)
    saved = {register: target.read32(register) for register in registers}
    timer = None
    try:
        target.write32(DBGMCU_APB7FZR, saved[DBGMCU_APB7FZR] & ~DBG_LPTIM1)
        target.write32(PWR_DBPR, saved[PWR_DBPR] | 1)
        wait_bits(target, PWR_DBPR, 1, 1, "backup-domain write access")
        bdcr = saved[RCC_BDCR1]
        if lsetrim is not None:
            bdcr = (bdcr & ~LSETRIM_MASK) | (lsetrim << 13)
        if lsedrv is not None:
            bdcr = (bdcr & ~LSEDRV_MASK) | (lsedrv << 3)
        configure_lse(target, bdcr | 0x81)
        target.write32(RCC_APB7ENR, saved[RCC_APB7ENR] | (1 << 11))
        if target.read32(LPTIM1_CR) & 1:
            if target.read32(RCC_CCIPR3) & 0xC00 != 0xC00:
                raise RuntimeError("Running LPTIM1 does not use LSE")
            if target.read32(LPTIM1_CFGR) & 1 or target.read32(LPTIM1_CR) & (1 << 4):
                raise RuntimeError("LPTIM1 uses external counting or reset-after-read")
        else:
            timer = {
                register: target.read32(register)
                for register in (LPTIM1_CR, LPTIM1_CFGR, LPTIM1_DIER, LPTIM1_ARR)
            }
            target.write32(RCC_CCIPR3, (saved[RCC_CCIPR3] & ~0xC00) | 0xC00)
            target.write32(LPTIM1_CFGR, 0)
            target.write32(LPTIM1_DIER, 0)
            target.write32(LPTIM1_CR, 1)
            target.write32(LPTIM1_ICR, 1 << 4)
            target.write32(LPTIM1_ARR, 0xFFFF)
            wait_bits(target, LPTIM1_ISR, 1 << 4, 1, "LPTIM1 autoreload update")
            target.write32(LPTIM1_ICR, 1 << 4)
            target.write32(LPTIM1_CR, 5)
        bdcr = target.read32(RCC_BDCR1)
        print(
            f"{hexcolor("DE70FF")}testing board ID {reset}{get_chip_id(target)} {hexcolor("DE70FF")}with settings:{reset}"
        )
        print(f"{hexcolor("42FF54")}LSEDRV{reset}:  {(bdcr >> 3) & 3}")
        print(f"{hexcolor("42FF54")}LSETRIM{reset}: {(bdcr >> 13) & 3}")
        if lsetrim is not None or lsedrv is not None:
            time.sleep(4)
        yield
    finally:
        with error_logger("failed to restore LSE counter state"):
            if timer is not None:
                target.write32(LPTIM1_CR, 0)
                target.write32(LPTIM1_CFGR, timer[LPTIM1_CFGR])
                target.write32(LPTIM1_DIER, timer[LPTIM1_DIER])
                target.write32(LPTIM1_CR, 1)
                target.write32(LPTIM1_ICR, 1 << 4)
                target.write32(LPTIM1_ARR, timer[LPTIM1_ARR])
                wait_bits(target, LPTIM1_ISR, 1 << 4, 1, "LPTIM1 restore")
                target.write32(LPTIM1_ICR, 1 << 4)
                target.write32(LPTIM1_CR, timer[LPTIM1_CR])
            configure_lse(target, saved[RCC_BDCR1])
            for register in (RCC_CCIPR3, RCC_APB7ENR, PWR_DBPR, DBGMCU_APB7FZR):
                target.write32(register, saved[register])

def read_lse(target, rate, period):
    # uses three readings to check for stability of swd readout
    for _ in range(10):
        reads = []
        for _ in range(3):
            before = time.monotonic()
            count = target.read32(LPTIM1_CNT)
            after = time.monotonic()
            reads.append((count, (before + after) / 2, after - before))
        a, b, c = (r[0] for r in reads)
        if (b - a) % period + (c - b) % period < rate / 20:
            return reads[1]
    raise RuntimeError("LPTIM1 reading unstable, check SWD connection")

def read_hse(target):
    before = time.monotonic()
    count = target.read32(TIM2_CNT)
    after = time.monotonic()
    return count, (before + after) / 2, after - before

class Counter:
    def __init__(self, rate, period):
        self.rate = rate
        self.period = period
        self.previous = None
        self.total = 0
        self.samples = []

    def add(self, count, host, trip):
        if self.previous:
            elapsed = host - self.previous[1]
            step = (count - self.previous[0]) % self.period
            if (
                elapsed > 0.9 * self.period / self.rate
                or abs(step - elapsed * self.rate) > self.rate * 0.05
            ):
                raise RuntimeError("counter jumped unexpectedly, check host resources")
            self.total += step
        self.previous = (count, host)
        self.samples.append((host, trip, self.total))

    def ppm(self):
        # drops the slowest readouts for accuracy
        limit = sorted(s[1] for s in self.samples)[len(self.samples) // 2]
        best = [s for s in self.samples if s[1] <= limit]
        slope, error = slope_and_error(
            [s[0] for s in best], [s[2] / self.rate for s in best]
        )
        return (slope - 1) * 1e6, error * 1e6

def measure(target, duration, interval):
    prescaler = 1 << ((target.read32(LPTIM1_CFGR) >> 9) & 7)
    lse = Counter(LSE_HZ / prescaler, target.read32(LPTIM1_ARR) + 1)
    hse = Counter(HSE_HZ, WRAP)
    begin = time.monotonic()
    next_report = begin + 30
    try:
        while time.monotonic() - begin < duration:
            check_clock(target)
            hse.add(*read_hse(target))
            lse.add(*read_lse(target, lse.rate, lse.period))
            if time.monotonic() >= next_report and len(hse.samples) >= 10:
                next_report += 30
                print(
                    f"{time.monotonic() - begin:6.0f}s // LSE: {lse.ppm()[0]:+8.2f} ppm // HSE: {hse.ppm()[0]:+8.2f} ppm"
                )
            time.sleep(interval)
    except KeyboardInterrupt:
        print("interrupt received, stopping test")
    return lse, hse

def main():
    parser = argparse.ArgumentParser(description="measure stm32wba65 crystal accuracy and test parameters")
    parser.add_argument(
        "--time",
        type=float,
        default=30,
        help="runtime in seconds",
    )
    parser.add_argument(
        "--interval",
        type=float,
        default=0.1,
        help="sample interval in seconds",
    )
    parser.add_argument(
        "--frequency",
        type=int,
        default=100_000,
        help="SWD frequency in Hz",
    )
    parser.add_argument(
        "--hsetrim",
        type=lambda value: int(value, 0),
        help="HSETRIM override from 0x0 to 0x63",
    )
    parser.add_argument(
        "--lsetrim", type=lambda value: int(value, 0),
        help="LSETRIM override from 0 to 3",
    )
    parser.add_argument(
        "--lsedrv", type=lambda value: int(value, 0),
        help="LSEDRV override from 1 to 3",
    )
    args = parser.parse_args()
    if not args.time > 0:
        parser.error("--time must be a positive number of seconds")
    if not 0 < args.interval <= 0.5:
        parser.error("--interval must less than or equal to 0.5 seconds")
    if args.frequency <= 0:
        parser.error("--frequency must be positive")
    if args.hsetrim is not None and not 0 <= args.hsetrim <= 63:
        parser.error("--hsetrim must be 0x0 - 0x63")
    if args.lsetrim is not None and not 0 <= args.lsetrim <= 3:
        parser.error("--lsetrim must be 0-3")
    if args.lsedrv is not None and not 1 <= args.lsedrv <= 3:
        parser.error("--lsedrv must be 1-3")

    with halted_target(args.frequency) as target:
        ecscr1 = target.read32(RCC_ECSCR1)
        original = (ecscr1 & TRIM_MASK) >> TRIM_SHIFT
        trim = original if args.hsetrim is None else args.hsetrim
        try:
            if args.hsetrim is not None:
                set_trim(target, trim)
                time.sleep(4)
            with lse_counter(target, args.lsetrim, args.lsedrv):
                print(f"{hexcolor("42FF54")}HSETRIM{reset}: 0x{trim:02x}\n")
                print(f"{hexcolor("FFFF70")}crystal test starting, measuring for {args.time:g}s:{reset}")
                lse, hse = measure(target, args.time, args.interval)
        finally:
            if args.hsetrim is not None:
                with error_logger("failed to restore HSETRIM, restart board"):
                    set_trim(target, original)

    if len(hse.samples) < 10:
        sys.exit("not enough samples, increase run time")
    (lse_ppm, lse_error), (hse_ppm, hse_error) = lse.ppm(), hse.ppm()
    elapsed = hse.samples[-1][0] - hse.samples[0][0]
    print(f"\n                         ✨💎🔮{hexcolor("FF64CA")}crystal test run completed{reset}🔮💎✨")
    print(f"\n{hexcolor("FF86DE")}after comparing {len(hse.samples)} samples over {elapsed:.0f}s, the estimated error is:{reset}")
    print(f"LSE vs host: {lse_ppm:+.2f} ppm (sample fit error: {lse_error:.2f})")
    print(f"HSE vs host: {hse_ppm:+.2f} ppm (sample fit error: {hse_error:.2f})")
    print(f"LSE vs HSE:  {lse_ppm - hse_ppm:+.2f} ppm\n")
    print_chrony_data()

if __name__ == "__main__":
    main()
