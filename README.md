# Bono

Bono is free, open-source firmware for the M-VAVE FM-1. It turns the synth into a four-layer instrument for ambient techno, dub and breaks. Write a kick and snare, lock the sub, and turn ALGORITHM to hear the parts around them change. Timed Auto Travel can keep the piece moving while you play another instrument.

## First listen

Press PLAY for Silt Return. From HOME, turn PRESETS, press REC to recall a song, then press PLAY if the transport is stopped.

| Factory song | Listen for |
|---|---|
| Silt Return | A round sub, offbeat brass and space for the echo. |
| Switchyard | A broken kick pattern, ghost snares and Wurli replies. |
| Night Relay | Half-time drums, copper sub and a tine melody. |
| Slip Cut | A rearranged four-bar stereo break. |
| Counterweight | A hand-written beat on the third layer. The second-layer sub is locked while the two higher voices travel. |
| Ghost Siding | Sparse ticks and a written Wood Sub phrase. Its starting layers already carry +13 of Travel. |

After power-on, the first recall of each song plays the audition seed. A second recall can vary the journey. Blank Session gives you four empty grids. In every song, each layer can follow the Conductor, borrow a scored part or play a pattern you write. HOME’s ALGORITHM knob and timed Auto Travel use the same musical rules. Open several changes of distance to hear a new beat and a new set of sounds arrive in stages. [Playing guide](BONO.md)

## Download

The release includes the FM-1 update package, corresponding source, licence notices, checksums and an emulator for Apple Silicon Macs. Unzip the desktop package and run `bash launch.sh` inside it. [Latest release](https://github.com/pietrobolcato/bono/releases/latest)

For hardware, make and verify a whole-flash backup and establish a recovery route for your particular FM-1 before installing custom firmware. With the stock bootloader, recovery from firmware that cannot start can require a USB_KEY dongle. Hardware testing of this first Bono release is pending. [Recovery notes](ambplus/handoff/SAFE_FLASH_GATES.md)

## Source

Bono grew out of Pietro Bolcato’s Tono firmware, built on JIANT, Felucca and contributions from fm1-amb. Their history and notices are included here. [Tono](https://github.com/pietrobolcato/tono) · [Licensing and credits](LICENSING.md) · [Build and release](docs/bono/RELEASING.md)
