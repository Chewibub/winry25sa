# Winry 25SA QMK Keyboard

Custom QMK firmware for the **Winry 25SA** (5x5 macropad with STM32F072CBT6).

This board is **not in the official QMK repository**. It uses direct-pin wiring (no matrix — each key has its own GPIO pin).

## Hardware

| Property | Value |
|---|---|
| MCU | STM32F072CBT6 |
| Bootloader | stm32-dfu |
| Keys | 25 (5x5 grid) |
| LEDs | 40x WS2812 (pin TBD) |
| USB VID/PID | 0xF1F1 / 0x0025 |

## Pin Map

```
Row 1: A9   A10  A13  A15  B3
Row 2: A8   B15  A14  B5   B4
Row 3: B14  A1   C13  B7   B6
Row 4: B13  A2   A0   B9   B8
Row 5: B12  B1   B2   B10  B11
```

## Keymaps

- **default** — Simple test keymap (1-0, a-o)
- **new** — Macro keymap with timed loops

## Installation

Copy this folder into your QMK firmware tree:

```bash
cp -r . ~/qmk_firmware/keyboards/winry/winry25sa
```

Then compile and flash:

```bash
qmk flash -kb winry/winry25sa -km new
```

## Entering Bootloader

Hold the **BOOT0** button on the PCB while plugging in USB.
