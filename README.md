# Bono

Bono is free, open-source firmware for the M-VAVE FM-1. It turns the synth into a four-layer instrument for ambient techno, dub and breaks. Write a kick and snare, lock the sub, and turn ALGORITHM to hear the parts around them change. Flow can carry a set while you play another instrument.

**[Play Bono in your browser](https://pietrobolcato.github.io/bono/)** · **[Get the firmware for free](https://github.com/pietrobolcato/bono/releases/latest)**

## First listen

On the web, click **Play** or press **Space** to hear *Silt Return*. Tap the display to enlarge it. Press **?** to see which computer keys play notes. [SynthKit](https://synthkit.dev/) provides the panel, and [fm1-emu](https://github.com/joakimeriksson/fm1-emu) runs the released firmware. For the original output level, choose **Settings → Web output → Direct**.

At power-on, Splice plays as the record slides together. Press PLAY for Silt Return. From HOME, turn PRESETS, press REC to recall a song, then press PLAY if the transport is stopped.

| Factory song | Listen for |
|---|---|
| Silt Return | A round sub, offbeat brass and space for the echo. |
| Switchyard | A broken kick pattern, ghost snares and Wurli replies. |
| Night Relay | Half-time drums, copper sub and a tine melody. |
| Slip Cut | A rearranged four-bar stereo break. |
| Counterweight | A hand-written beat on the third layer. The second-layer sub is locked while the two higher voices travel. |
| Ghost Siding | Sparse ticks and a written Wood Sub phrase. Its starting layers already carry +13 of Travel. |
| Glass Buoy | Hollow percussion, a round sub and clipped dub chords at 128 BPM. |
| Sluice | A faster broken pulse, a twin sub and gated chords at 135 BPM. |
| Quicksilver | An F minor opening at 129 BPM. A broken beat falls away, then a straight kick pushes the sliding lead forward. |
| Last Lantern | Two voices over a low Moon Glass swell, with an F♯ answer. |
| Wire Choir | A high voice and Blue Hour chords over a cut break. |
| After Image | Silver-bright Acid leaves whole phrases open for Moon Glass. |
| Sun Pillar | A glass loop against shifting Orbit kicks. |
| Red Horizon | A Far Cornet line over a long Ochre swell and broken drums. |

After power-on, the first recall of each song plays the audition seed. A second recall can vary the journey. Blank Session gives you four empty grids. In every song, each layer can follow the Conductor, borrow a scored part or play a pattern you write. [Playing guide](BONO.md)

While stopped, check the Quicksilver preview before pressing REC. If it shows **MASTER 80% ON RECALL**, turn MASTER first to choose a quieter level.

Hold HOME and tap ARP to open Zen. Tap SCL to switch between Port of Echoes and Break Grid. The station platform and quayside share a commuter in an orange scarf. In Port, each musical return brings its original camera shot back. Press HOME to leave Zen.

## Play the mix on HOME

Select **Master**. Try Glass Buoy. Turn K3 right once to echo the next stab, then turn K1 left to lift out the bass. Return K1 to **Full** on the downbeat. K2 sweeps the filter and K4 drops a beat or rolls the kit. Hold HOME for global Density on K2. [All four controls](BONO.md#play-the-mix)

## Play each part

Turn SELECT to a layer. Try Glass Buoy’s fourth layer with **Shade** two clicks right and **Drift** three left. Turn **Swell** right once and the strings bloom into beat four of the next bar. Switch to the other pad for short answers and echo. The controls follow drums, bass, replies, beds and recorded breaks in your own arrangements too. [Layer controls](BONO.md#play-a-layer)

## Follow a set or steer it

On HOME, turn ALGORITHM to mix the arrangement by hand. Tap GLO for Flow. The star marks the current pulse and energy. The gold line shows the next four moves. Turn SELECT to browse the route and press REC to jump on the next downbeat.

In **Endless** with **Both** and **Auto** on, a distinctive part can step out for several minutes. Try *Quicksilver*. After its 96-bar opening, listen for a different instrument taking the acid line’s place. A later Memory can bring that line back over a changed beat. To keep it playing, select L3 on HOME and hold HOME while tapping PLAY. [How Flow works](BONO.md#bono--flow)

Hold HOME and turn ALGORITHM with Master selected to open Explore. K1 aims between broken and even beats. K2 sets the energy. Press REC to go or HOME to cancel. The automatic route can carry on from your new direction.

To hear Glass Buoy grow beyond its 96-bar opening, leave Motion at 45 and Auto on. With Endless, Both and bar timing, Auto FX can give a part a short rest or filter it while the other parts play on. Use GLO → EDIT → Handoffs to switch Auto FX off.

## Download

For Dialogue with Tono 1.5-opt and Symbiosis 0.4, see the [Symbiosis setup](ambplus/CONTROLS.md#symbiosis-on-two-fm-1s). The separate experimental Mac app is optional.

Select **BONO** for USB MIDI and audio. During an update the loader uses **BONO Update**. The package identifier remains FM-1_992.

The release includes the FM-1 update package, corresponding source, licence notices, checksums and an emulator for Apple Silicon Macs. Unzip the desktop package and run `bash launch.sh` inside it. [Latest release](https://github.com/pietrobolcato/bono/releases/latest)

For hardware, make and verify a whole-flash backup and establish a recovery route for your particular FM-1 before installing custom firmware. With the stock bootloader, recovery from firmware that cannot start can require a USB_KEY dongle. Physical testing of 0.8-opt is pending. [Recovery notes](ambplus/handoff/SAFE_FLASH_GATES.md)

## Source

Bono grew out of Pietro Bolcato’s Tono firmware, built on JIANT, Felucca and contributions from fm1-amb. Their history and notices are included here. [Tono](https://github.com/pietrobolcato/tono) · [Licensing and credits](LICENSING.md) · [Build and release](docs/bono/RELEASING.md)
