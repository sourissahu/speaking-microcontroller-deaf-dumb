# Pinout and Wiring

This document describes how the Speaking Microcontroller is wired. The firmware in `firmware/speaking_microcontroller.c` expects exactly this pin map.

## Block diagram

```
 8 push buttons --> ATmega328P --UART (9600 baud)--> DFPlayer Mini --> speaker
                        |                                  ^
                        +---- BUSY input (PC0) <-----------+
                        +---- status LED (PB5)
```

## Microcontroller pin map (ATmega328P, 16 MHz)

| Function            | ATmega328P pin | Arduino Uno pin | Direction | Notes                                   |
|---------------------|----------------|-----------------|-----------|-----------------------------------------|
| DFPlayer RX         | PD1 (TXD)      | D1              | Output    | Through a 1 kOhm series resistor        |
| Button 1            | PD2            | D2              | Input     | Active low, internal pull-up            |
| Button 2            | PD3            | D3              | Input     | Active low, internal pull-up            |
| Button 3            | PD4            | D4              | Input     | Active low, internal pull-up            |
| Button 4            | PD5            | D5              | Input     | Active low, internal pull-up            |
| Button 5            | PD6            | D6              | Input     | Active low, internal pull-up            |
| Button 6            | PD7            | D7              | Input     | Active low, internal pull-up            |
| Button 7            | PB0            | D8              | Input     | Active low, internal pull-up            |
| Button 8            | PB1            | D9              | Input     | Active low, internal pull-up            |
| DFPlayer BUSY       | PC0            | A0              | Input     | Low while a track is playing            |
| Status LED          | PB5            | D13             | Output    | On while a phrase is being played       |

PD0 (RXD) is not used by the firmware because the DFPlayer is only sent commands.

## DFPlayer Mini connections

| DFPlayer pin | Connect to                                   |
|--------------|----------------------------------------------|
| VCC          | +5 V                                         |
| GND          | GND                                          |
| RX           | PD1 (TXD) through a 1 kOhm resistor          |
| TX           | Not connected                                |
| BUSY         | PC0                                          |
| SPK_1        | Speaker terminal 1                           |
| SPK_2        | Speaker terminal 2                           |
| DAC_R / DAC_L| Not used (optional line-out to an amplifier) |

The speaker is a 4 to 8 Ohm, 1 to 3 W type connected directly across SPK_1 and SPK_2. Do not connect either speaker terminal to ground.

## Buttons

Each button connects its input pin to GND when pressed. No external resistors are needed because the firmware enables the internal pull-ups.

```
 MCU pin ----+
             |
          [button]
             |
 GND --------+
```

## Power

- Supply: 5 V, at least 500 mA (the speaker draws current in bursts while playing).
- Place a 100 uF electrolytic capacitor and a 100 nF ceramic capacitor across 5 V and GND close to the DFPlayer to reduce audio noise and resets.
- All grounds (microcontroller, DFPlayer, buttons, speaker supply) must be common.

## Audio files

Format the microSD card as FAT32 and copy the phrases to the root of the card named `0001.mp3` to `0008.mp3`. Button N plays file `000N.mp3`.

| Button | File       | Suggested phrase |
|--------|------------|------------------|
| 1      | 0001.mp3   | Yes              |
| 2      | 0002.mp3   | No               |
| 3      | 0003.mp3   | Thank you        |
| 4      | 0004.mp3   | Please help me   |
| 5      | 0005.mp3   | I need water     |
| 6      | 0006.mp3   | I am hungry      |
| 7      | 0007.mp3   | I need a doctor  |
| 8      | 0008.mp3   | Please call my family |

The phrases are only suggestions. Record any message you like and replace the file; no firmware change is required.

## Programming notes

- On an Arduino Uno, the USB serial adapter shares PD0 and PD1 with the DFPlayer link. Disconnect the DFPlayer RX wire while uploading through the bootloader, then reconnect it.
- Using an ISP programmer (USBasp, AVRISP) avoids the shared-UART issue entirely.

## Bill of materials

| Qty | Part                                   |
|-----|----------------------------------------|
| 1   | ATmega328P (or an Arduino Uno board)   |
| 1   | 16 MHz crystal with two 22 pF capacitors (bare chip only) |
| 1   | DFPlayer Mini MP3 module               |
| 1   | microSD card, FAT32                    |
| 1   | Speaker, 4 to 8 Ohm, 1 to 3 W          |
| 8   | Momentary push buttons                 |
| 1   | 1 kOhm resistor (DFPlayer RX)          |
| 1   | LED with a 330 Ohm resistor            |
| 1   | 100 uF electrolytic and 100 nF ceramic capacitor |
| 1   | 5 V power supply                       |
