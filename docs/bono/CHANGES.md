# Bono 0.8-opt · Returning Voices

In an Endless set the acid line can fade away at a break, leave space for another instrument and return many minutes later over a different beat. The same rule listens for distinctive parts in other songs and your own arrangements, including Solar, voice and gliding leads.

1. Start at low volume. Choose **Quicksilver** on HOME. Turn MASTER to set a comfortable level before pressing REC.
2. On GLO → Flow use **Endless**, **Both** and **Auto On**. Try **Fast** and **85% Memory**. Press PLAY. Give the 96-bar opening time to finish. A break can hand one part to a new player over two bars.
3. To keep the acid line, select L3 on HOME, hold HOME and tap PLAY during the opening. A locked Silver or Moon part now keeps cycling through its written bars. Manual parts and locked layers stay under your control.

Memory at zero skips deliberate returns. Saving captures the current arrangement. The history of absent parts belongs to the current performance. Existing save format and Symbiosis protocol are unchanged.

# Bono 0.7-opt · Dialogue

Bono can pick up a short melodic line from Tono and play it on an unlocked part. The spacing between notes can also change where a kick or snare lands. Flow keeps its own pace and can respond to the energy of the other instrument.

### Try a duet

1. Pair this firmware with **Tono 1.5-opt** and the separate **Symbiosis 0.4** Mac app. Connect both FM-1s over USB. Choose The Blue Hour on Tono and Glass Buoy on Bono. Leave both stopped. Set Tono’s Harmony clock to Internal.
2. On each instrument open GLO and turn K4 Auto on. Start at low monitoring volume. In Symbiosis choose Dialogue, Half time, 124 BPM and seed 629. Press **Link & play**. Listen for the first handoff around 46 seconds.
3. A sound lock keeps a layer out of the new exchange. Hold changes pauses new answers. Manual takes over the mix while the music continues. To play independently, lower both local levels before using **Detach**.

Unlinked Auto keeps its existing behaviour. The exchange uses temporary performance data. Written notes and saved songs keep their format. **Classic** retains the earlier link, and the app falls back to it if either instrument lacks Dialogue.

The firmware and desktop emulator are separate from the Mac app. The desktop emulator starts with MIDI disabled. Physical testing is pending. Check the test card, verify backups and establish a recovery route for each unit before considering installation.

# Bono 0.6.1-opt

Bono now runs its own sequencer without also ticking the unused legacy pattern engine. Drums, Acid, generated parts, manual patterns and live gestures keep their existing timing.

The mixer has more time to finish each block during dense passages, including when the FM-1 sends audio to Symbiosis over USB. The delay keeps all its taps and the track filter uses the same low-pass response. The overload guard and limiter remain enabled.

Standalone playback, MIDI controls, local output mute and the save format are unchanged. The test card includes strict emulator measurements and upgrade checks. Physical FM-1 verification is pending.

For a duet, pair with Tono 1.3.1-opt. See the [Symbiosis setup](../../ambplus/CONTROLS.md#symbiosis-on-two-fm-1s). The Mac app is separate.

# Bono 0.6-opt

Monitor both FM-1s through headphones on your Mac without hearing the instruments in the room. Each FM-1 continues sending its stereo mix over USB while its speaker and headphone jack fade to silence together.

Use Tono 1.3-opt and Bono 0.6-opt with the separate Symbiosis Mac app (build 3). Select your Mac headphones, stop both instruments and choose **USB + EP emulator**. Check **Mute FM-1 outputs**, then **Link & play**. Press **G** in the rehearsal window to switch the FM-1 outputs back on or off during a set. Leave the box off with older firmware or use the MIDI-only link for an analogue mixer.

**Detach** restores local sound during playback. **End set** stops both instruments. If a muted link times out, playback stops quietly until you play again. The mute belongs to the session. Standalone playback and saved songs keep their existing settings.

On the instrument, see GLO → Harmony → HOME + EDIT → Tempo. Read the [Symbiosis setup](../../ambplus/CONTROLS.md#symbiosis-on-two-fm-1s) before linking. The Mac app is separate from these firmware downloads.

# Bono 0.5-opt

- The optional [Symbiosis duet](../../ambplus/CONTROLS.md#symbiosis-on-two-fm-1s) follows a Mac pulse alongside Tono 1.2-opt. The development USB serial console is disabled. USB MIDI and stereo audio remain available.
- Between display frames, the firmware reads the panel once per millisecond while the hardware scanner accumulates encoder movement.

- Sun Pillar has a new syncopated Orbit kit rhythm. Red Horizon pairs an eight-bar Muted Cornet line with Hush kit. In Last Lantern, Moon Glass supports the duet and the high answer lands on F♯. Saved songs that use Orbit kit also play its updated rhythm.
- Six Pad sounds join the picker. Last Lantern, Wire Choir and After Image put them on dub, breaks and Acid. Existing song and patch numbers stay in place.
- Port of Echoes replaces Train Ride. The lights listen for quiet hits at the startup level. Both Zen views keep the Bono wordmark.
- Break Grid replaces Contour. Open Zen with HOME + ARP and tap SCL to switch between Port of Echoes and Break Grid. Each sixteenth listens to the live mix. The active tile keeps its gold edge. The bottom progress line is gone.
- Port of Echoes follows the live mix through four districts with four camera angles. Flow remembers the opening shot for each musical return. The film also runs on written patterns with Auto off. Shots follow musical density. The cab has a full view of the track, and harbour cranes keep their scale as the camera pans.
- Bass and Lead offer Acid in SEQ. Phrase, Density, Accent and Slide take effect at the next bar. REC captures the playing line to My grid.
- Quicksilver plays a 96-bar take at 129 BPM. L3 starts on Silver Acid. Edit the line to take it over. The Silver kit, Silver sub, Signals and Cold glass parts are available to other songs.
- Port adds a station platform, passengers, a figure on the quay, low mist and snow. A recalled shot keeps its weather and cast.
- Score timings expand in the pool at startup. Previous slot IDs and the original 4,972 events are preserved.
- Link a supported control with HOME + LFO. The chain shows which slots move the value. The LFO page shows the estimated range.
- MASTER starts at the lower of the physical position and 15%. If the 15% startup limit is untouched, Quicksilver can offer 80% on a stopped recall. Turning MASTER sets your own limit.
- SAVE has 32 slots with optional seven-character names and 48 coloured icons. K4 can rename an occupied slot without replacing its music. Slots 1–8 retain their previous addresses.
- Drop the unused sung-word dictionary from the image. Keep the wordless voices, put the shared bus mixers in fast RAM and avoid recalculating inactive insert filters.

# Bono 0.4-opt

- On HOME, SELECT a layer for live knobs. Drums, bass, short replies, sustained parts and the printed break use their own banks. The fourth knob cues a single bar. HOME + EDIT shows the controls for the current part.
- Turn held HOME + K2 for Density on a performance layer. Use EDIT → MODE for the underlying macros. Saved slots and Flow keep their format. Recall clears the live offsets.
- Splice opens with four moving pieces of vinyl and a short cue. Animation off holds the final frame. Recovery skips the cue.
- The mixer shares work from recorded breaks across both cores and reduces repeated calculations when the Master filter holds steady. The load guard can still shorten tails under heavy use.

# Bono 0.3-opt

- HOME Master now has four live controls. Floor and Filter hold their settings. Throw and Break are one-shot gestures. [Try them on Glass Buoy](../../BONO.md#play-the-mix).
- Hold HOME and turn K2 to set saved global Density. Shared delay settings remain in GLO → FX → Delay. HOME controls on individual layers are unchanged.
- The live controls reset on song recall. Existing saved mixes, factory arrangements, Flow, Explore, USB names and the eight-slot format carry over from 0.2-opt.
- On-device Help covers both Master banks and each gesture. Physical testing is pending. See the release test card for load guard results.

# Bono 0.2-opt

## New in this release

- USB audio, MIDI and the serial console identify the instrument as BONO. The update port appears as BONO Update.
- Glass Buoy and Sluice join the six existing songs. Both use four editable lanes. Keep Motion at 45 for the written opening. Select Motion 0 and switch Auto off for a fixed take.
- Flow brings Pace, Change, Memory and Auto together. Memory can bring a hook back on an earlier instrument over a new beat. In Endless, the kit and sub can change on separate downbeats.
- Explore uses the animated Flow map. Hold HOME and turn ALGORITHM with Master selected. Aim with K1 and K2. REC starts the move on the next downbeat. HOME cancels before that beat.
- In Auto FX, six occasional transitions can make space for a new section. Filters and short rests act on selected parts while their effects decay.
- Opening a saved song starts a new route. A manually changed sound or pattern gets four moves to settle. Sound locks and written lines are respected.

## Compatibility

Bono uses the existing eight user slots and FM-1_992 package identity. Bono no longer decodes its slots as JIANT arranger projects. The new scored groove identifiers occupy 18 through 25. Keep saves using those parts on this build or a compatible successor. Keep a complete backup of your previous firmware and data before an upgrade. See the release test card for current limitations.
