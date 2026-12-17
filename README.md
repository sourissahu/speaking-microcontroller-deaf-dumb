# Speaking Microcontroller for Deaf & Dumb

A button-based communication aid for people with speech and hearing impairments. Each push button is tied to a pre-recorded phrase. Pressing a button makes the system speak that phrase aloud through a speaker, in real time and without any gesture recognition. The phrases are stored as audio files on a microSD card, so they can be changed at any time without touching the firmware.

The firmware is written in C for an ATmega328P (Arduino Uno compatible) and plays the audio through a DFPlayer Mini module.

## Features

- 8 push buttons, each mapped to one spoken phrase
- Instant response with debounced button handling
- Customizable audio messages: replace an MP3 file on the microSD card to change what a button says
- Status LED lights up while a phrase is playing
- Adjustable volume (set in one line of firmware)
- Small bare-metal C codebase with no external libraries (avr-libc only)

## How it works

1. On power-up the microcontroller waits for the DFPlayer Mini to start, selects the microSD card and sets the volume.
2. The main loop scans the 8 buttons using the internal pull-up resistors (a pressed button reads low).
3. When a debounced press is detected, the microcontroller sends a "play track N" command to the DFPlayer Mini over UART at 9600 baud.
4. The DFPlayer Mini decodes `000N.mp3` from the card and drives the speaker directly.
5. The BUSY line from the DFPlayer tells the firmware when the phrase has finished, so new presses are not processed in the middle of a message.

## Hardware

| Part | Purpose |
|------|---------|
| ATmega328P or Arduino Uno | Reads the buttons and controls the audio module |
| DFPlayer Mini | Plays the MP3 phrases from the microSD card |
| microSD card (FAT32) | Stores the phrases as `0001.mp3` to `0008.mp3` |
| Speaker, 4 to 8 Ohm, 1 to 3 W | Audio output |
| 8 momentary push buttons | One per phrase |
| LED and 330 Ohm resistor | Playback indicator |

The complete pin map, wiring tables and bill of materials are in [docs/pinout_and_wiring.md](docs/pinout_and_wiring.md).

## Repository layout

```
.
|-- firmware/
|   `-- speaking_microcontroller.c    firmware source (C, avr-gcc)
|-- docs/
|   `-- pinout_and_wiring.md          pin map, wiring and parts list
`-- README.md
```

## Build and flash

Requirements: `avr-gcc`, `avr-libc` and `avrdude`.

```
avr-gcc -mmcu=atmega328p -Os -Wall -o speaking.elf firmware/speaking_microcontroller.c
avr-objcopy -O ihex -R .eeprom speaking.elf speaking.hex
```

Flash with an Arduino Uno (bootloader):

```
avrdude -c arduino -p m328p -P <serial-port> -b 115200 -U flash:w:speaking.hex
```

Or flash with an ISP programmer:

```
avrdude -c usbasp -p m328p -U flash:w:speaking.hex
```

The firmware assumes a 16 MHz clock. If you use a different clock, change `F_CPU` at the top of the source file. On an Arduino Uno, disconnect the DFPlayer RX wire while uploading through the bootloader, because the USB serial link shares the same pins.

## Customizing the phrases

1. Format the microSD card as FAT32.
2. Record or generate your phrases as MP3 files.
3. Name them `0001.mp3` to `0008.mp3` and copy them to the root of the card.
4. Button N plays file `000N.mp3`.

To change the volume, edit `DEFAULT_VOLUME` (0 to 30) in the firmware. To use fewer or more buttons, adjust `NUM_BUTTONS` and the button mapping in `buttons_init()` and `button_down()`.

## Possible extensions

- Volume up and down buttons
- A second bank of phrases selected with a mode switch
- An LCD or OLED that shows the text of the phrase being spoken
- A rechargeable battery with a charging module for portable use
- A speaker amplifier for noisy environments

## License

No license has been selected yet. Add a `LICENSE` file to specify how others may use this project.
