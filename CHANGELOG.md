# Changelog

OberVave for the M-VAVE FM-1 (and, as a beta, the M-Vave SMK-37). Newest first. Each release is on
[GitHub](https://github.com/zvenson/obervave/releases) and on [the Firmware Hub](https://thefirmwarehub.com/firmware/obervave/).

## 4.1 – 2026-12-31

From a player with two FM-1s who asked for more filters and for ducking. Thank you.

- **Six new filter types** (FILTER, TYPE), after SEM:
  - **NOTCH 2, NOTCH 3**: two or three notches; **BP 2, BP 3**: two or three bands. They sit evenly spaced around the
    cutoff, and MORPH (FILTER +, KNOB 4) becomes **WIDTH**: 0.3 to 4.3 octaves from one to the next. CUTOFF, the filter
    envelope, the LFO and key tracking move them together, RESO makes them narrower.
  - **LO SHLF, HI SHLF**: a low and a high shelf at the cutoff. MORPH becomes **GAIN**, -18 to +18 dB (the middle is
    flat); RESO adds a bump at the corner. A boost lowers the whole sound by half as much, so it does not just overdrive.
- **SIDECHAIN**: ducking, with a page of its own under GLO, right after GLOBAL. **SOURCE** is the track that pushes the rest down, or
  any mix of A, B, C and D; **DUCK** how far, up to -36 dB; **RELEASE** how fast it comes back, 20 to 785 ms.
  - The source track itself is not ducked. The other tracks and every effect's return are, reverb tails too; MASTER's
    COMP comes after it.
  - A muted source still ducks: mute the kick and only its pumping stays.
  - Switch sources while you play: hold GLO, the first four black keys turn A, B, C and D on and off as a source. A
    source has a K in the mixer and on the page, which shows the four tracks and their meters too. Each pattern saves its own setting.
- **Quiet sounds are cleaner.** The output stage dropped two bits before its last step, so releases and tails faded out
  in coarse steps. They are kept now: 8 to 10 dB less noise and distortion on quiet notes. Loud ones sound as before.
- MORPH glides as CUTOFF does.
- The SMK-37 packages are 4.1 too.
- **If you automate the filter's TYPE by MIDI (CC 34):** the knob now spans twelve types, so the same CC value can pick
  another type than before. Saved sounds and patterns keep theirs.

## 4.0 – 2026-12-13

- **Wi-Fi, Ableton Link and Bluetooth MIDI** (FM-1). The FM-1's chip has a radio that its own firmware never used;
  OberVave now does. A new page under GLO, after SETUP: **NETWORK**, with three knobs:
  - **WIFI** OFF / JOIN / HOTSPOT. **HOTSPOT**: the FM-1 is the network, no router needed; its name and password are
    on the page, a phone or a laptop joins it. **JOIN**: the FM-1 joins your own Wi-Fi (2.4 GHz, WPA2). Give it the
    network once from a computer over USB: `python3 tools/obervave_wifi.py join "NETWORK" "PASSWORD"` (needs mido and
    python-rtmidi). It keeps only the WPA2 key made from the password, never the password, and joins again at every
    start; `obervave_wifi.py status` shows the page's lines, `forget` forgets every network.
  - **LINK** ON: **Ableton Link** with Live, Ableton Note and every Link app on the network (SETUP's SYNC shows it as
    LINK, a fifth setting). The tempo goes both ways, PLAY starts on the session's next bar (alone: the next beat),
    STOP from anyone stops all. The sequencer and the arps follow the session as they follow a MIDI clock, and CLK
    OUT passes the session's clock on over USB-MIDI.
  - **BT MIDI** ON: Bluetooth MIDI ("OberVave" and four digits): notes and CCs from a phone, a tablet or a computer.
  - **MIDI over Wi-Fi** (RTP-MIDI, Apple's network session): with an address, OberVave looks for a session on the
    network (Ableton Note: Settings, Link & MIDI; macOS: Audio MIDI Setup) and joins it. What OberVave sends over
    USB-MIDI goes there and to Bluetooth too, and the notes coming in over USB or the TRS jack go on to both (THRU).
  - The radio sleeps until you turn it on: an FM-1 that never does runs as 3.9. Turned on, the sound pauses for
    about a second while the radio calibrates, and the radio comes back on by itself at the next start.
  - The radio's software is Henri David's own stacks ([Optimist](https://github.com/w0ts/optimist)), as Charles
    Vestal's [fm1-base](https://github.com/charlesvestal/fm1-base) carries them, wired to this platform the way
    PolarPatch's [Arctic Scream](https://github.com/PolarPatch/Arctic-scream-FM-1) 2.1.9 did (its MIDI over Wi-Fi is
    from PolarPatch's FM-1 Again). Thank you all.
- The SMK-37 packages are 4.0 too, without the radio.

## 3.9 – 2026-12-12

- **MIDI clock: the sequencer started by hand stays in time.** With a MIDI clock coming in (SYNC AUTO, USB or TRS),
  OberVave followed the master's beat exactly only when the master had also sent START. Started here with PLAY
  while the clock was already running, it took over the tempo alone, rounded, and slid away from the master
  (about 60 ms a minute at 97 BPM). Now it locks to the clock in that case too and keeps the distance it had
  when you pressed PLAY. Started by the master's START it behaves as before: on the master's beat.

## 3.8 – 2026-12-05

- **The FM-1's second processor core is in use.** The chip has two cores; until now OberVave ran on one. The
  second now computes the reverb and part of the voices, so the first has much less to do: big sounds (8 voices,
  the 24 dB filter, chorus, delay and reverb together) have clear headroom. The sound itself is the same, with one
  difference: the reverb starts 5.8 ms later than before. From PRE-DLY 7 up that is taken off the pre-delay, so
  nothing changes; below that the reverb has up to 5.8 ms more pre-delay. If the second core ever fails to answer,
  OberVave carries on with one. SETUP shows "2ND …US STK …" when it opens: the second core's longest working time
  per audio block and its free stack. FM-1 only; the SMK-37 runs on one core as before.
  The second core's start-up code is from X0X by Charles Vestal, after Melodee's dual-core audio by Kerem Kilic,
  by way of SLOOP's dual-core branch by Andre Rezemini. Thank you.
- **Battery in the header** (FM-1): a small cell with three bars at the right of the top strip on the main pages;
  one bar turns yellow, empty turns red. SETUP's title still shows it in thirds.

## 3.7 – 2026-12-04

A release made from your GitHub issues and pull requests. Thank you all.

- **No more crackle after a save** (#18, #22; found and fixed by lionel-lints, #32): writing to the flash stops the
  sound for a moment. It waited only for the voices, so it could fall into a reverb or delay tail, or between two
  staccato notes. Now it waits until the output itself has been silent for 300 ms.
- **No more hanging notes** (lionel-lints, #33; first raised by genkigenki, #4): keys held through a program change to MONO / UNISON
  or the arp, through a track change, an octave change, or the same note on two MIDI channels are let go where they
  began. A recorded note held through a track change ends on the track it began on.
- **SETUP**, a fourth page under GLO (GLOBAL → OUTPUT → SCALE → SETUP):
  - **SYNC** AUTO / INT / USB / TRS (#27): which MIDI clock leads – any, none, only USB's or only the TRS jack's.
    SELECT on GLOBAL steps through the same four.
  - **CLK OUT** (#31): OberVave sends MIDI clock, start and stop over USB, 24 clocks a quarter on its own beat, so a
    drum machine or groovebox can follow it. The clock runs on while stopped; start comes with the first step (after
    a count-in). Off while an external clock leads.
  - **WHEEL** (#34): what the mod wheel (CC 1) moves – the LFO's depth as before, or CUTOFF, RESO, ENV AMT, LFO RATE.
  - **LIGHTS** (#21, #9; FM-1): a backlight, OFF / LOW / MID / HIGH. Every button and key glows, the lit ones stay
    brighter.
  - The page's title shows the **firmware version** and, on the FM-1, the **battery** in thirds (#16).
- **Name your sounds** (#11): MEMORY → SOUND has two more knobs. KNOB 3 picks the place (1-10), KNOB 4 its letter;
  SAVE writes the sound into the program with that name.
- The MASTER knob no longer clicks while a note sounds (the level glides); on the SMK-37, K1 follows at once
  (lionel-lints).
- GLOBAL's CPU time is the slowest audio block of the last 2 s; "!N" counts blocks that came too late (lionel-lints).
- SMK-37: each track's steps light the pads in the track's colour again (lionel-lints).
- Fixed: the message "SAVED: WRITES AT THE STOP" wrote two bytes past its buffer.
- The settings from 3.6 are kept.
- Identity `FM-1_9537`; SMK-37 `_9537`.

## 3.6.1 – 2026-12-03

- **Recording keeps the first note:** a key pressed a little before the 1 was only heard, not recorded – during the
  count-in (CLICK = COUNT-IN) and while a track waits for its bar (RECORDS ON THE BAR). Now a key up to a sixteenth
  (200 ms at most) before the 1 is the 1's note, with its length. Earlier than that it only sounds, as before, so a
  pickup you mean stays out of the 1.
- A note right on the bar a track starts recording on could be lost while the screen was drawing. Fixed.
- Identity `FM-1_9536`; SMK-37 `_9536`.

## 3.6 – 2026-12-03

- **Every note a chord:** GLO now has a third page, SCALE (GLOBAL → OUTPUT → SCALE), as on the VIBE FM: KEY, SCALE
  (major, minor, dorian, phrygian, mixolydian, harmonic minor, penta major / minor, blues), CHORD and TUNING.
  CHORD makes every key and every MIDI note play a chord: SCALE (the triad of the key's scale on that note, so C major
  gives C Dm Em F G Am Bdim; a note outside the scale takes the scale's note below), SCALE 7 (its seventh chord),
  MAJOR, MINOR, SUS4 or POWER. The chord goes in as notes struck together, so the arpeggiator arpeggiates it and REC
  and step entry write the whole chord.
- **Microtonal tunings** (asked for by a user): TUNING sets the pitch of every key – EQUAL (as always), JUST,
  PYTHAG, MEANTONE, WERCKM III and RAST (maqam: the third and the seventh a quarter tone flat), all relative to KEY;
  or 19-EDO, 24-EDO (quarter tones) and 31-EDO, where each key is one step and KEY's note around middle C stays put.
  The whole synth is tuned, the sequencer and the arp too.
- The settings from 3.5 are kept.
- The same on OberVave for the VIBE FM (F6 → SCALE): PLAY becomes CHORD and works for every note (MIDI, K1–K6, the
  pads), TUNING is new there too; PADS moved to ENTER on that page.
- Identity `FM-1_9536`; SMK-37 `_9536`.

## 3.5.5 – 2026-11-27

- **The newer FM-1s' screen:** on the units with the FM-1 / M-VAVE logo under the screen (most with the UC25HQ80 flash,
  0xB36014) the colours came out washed out, without reds, or the screen stayed blank. OberVave now sends the display
  M-VAVE's own settings, in M-VAVE's order (supplies, VCOM, 60 Hz, both gamma curves …) instead of leaving them at the
  panel's defaults. The first FM-1s look as before. As in Dinghy 0.6.1, after Jake Handy's h1 –
  [why and how](https://github.com/zvenson/dinghy/blob/main/docs/NEWER-FM1-SCREEN.md). Confirmed on a newer FM-1 with Dinghy 0.6.1's
  identical setup.
- Identity `FM-1_9535` (as 3.5); SMK-37 `_9535`.

## 3.5.4 – 2026-11-24

- **Stays in sync while you browse the pages:** with an external MIDI clock, switching pages (SEQ, MIXER, FX ...)
  pulled the sequencer off the master's beat. A page change redraws the whole screen, and OberVave only looked at the
  clock once the drawing was done, so the ticks arrived late and bunched up. Clock, START, CONTINUE and STOP are now
  taken the moment they arrive (USB and the TRS jack), whatever the screen is doing (#46, thanks dmochen).
- The same fix for OberVave on the VIBE FM (in its runtime) and in the Web Player.
- Identity `FM-1_9535` (as 3.5); SMK-37 `_9535`.

## 3.5.3 – 2026-11-23

- **Smooth pitch bend:** the bend now glides over a few milliseconds instead of jumping to each new value. A wheel
  only reports in steps (most MIDI keyboards send 128, the SMK-37's wheel about a hundred a side), and with a wider
  BEND range each one was an audible step; now it is one sweep. The glide lags the wheel by about 6 ms. Noticed on
  the SMK-37 – thank you!
- **SMK-37 (beta):** the first SMK-37 packages since 3.3-beta, so they bring 3.5's MEMORY page, the backup, the
  MASTER fix (3.5.1) and the locked MIDI clock (3.5.2) to the SMK-37 Pro, Elite and MKE-P37 as well.
- Identity `FM-1_9535` (as 3.5); SMK-37 `_9535`.

## 3.5.2 – 2026-11-13

- **Locked to an external MIDI clock:** with a master that sends START and clock (SYNC AUTO), the sequencer, the
  tracks and the arp now stay on the master's beat for good. Before, the clock only set the tempo and the beat slowly
  slid away (up to half a second in five minutes). Each quarter is now gently nudged back onto the master's (at most
  ~3 %, inaudible); a tempo change takes effect on the next beat, and the tempo is there after one quarter instead of
  four, so a master that starts its clock with PLAY leads from the second beat. Without a START (the clock running,
  OberVave started with its own PLAY) it follows the tempo as before. Written and tested on an FM-1 by adub671
  ([#25](https://github.com/zvenson/obervave/pull/25)), reported by dmochen and others
  ([#10](https://github.com/zvenson/obervave/issues/10), [#17](https://github.com/zvenson/obervave/issues/17)) –
  thank you!
- Identity `FM-1_9535` (as 3.5).

## 3.5.1 – 2026-11-13

- **MASTER works again:** VOLUME, DJ FILTER, DRIVE and COMP on the mixer's MASTER row now change the sound as you turn
  them – before, they only took effect with the next pattern change. Reported by dmochen
  ([#19](https://github.com/zvenson/obervave/issues/19)) – thank you!
- The browser simulator has the same fix.
- Identity `FM-1_9535` (as 3.5).

## 3.5 – 2026-11-12

- **Saving made simple: MEMORY.** SAVE opens one page with the 8 memory slots. A slot holds everything: the steps of
  all four tracks, their four sounds, the mixer, the effects and MASTER. KNOB 1 (or PRESETS) picks the slot, KNOB 2
  (or SELECT) the action, SAVE does it: **SAVE**, **LOAD**, **COPY**, **PASTE**, **INIT** and **SOUND** (the chosen
  track's sound into one of the 99 programs). SAVE, SAVE saves what you hear into its slot.
- **No auto-save any more.** What you play is a working copy of the slot loaded last; a `*` shows changes not saved
  yet. LOAD the same slot again and you are back to how it was saved. Anything that would throw changes away, or
  overwrite another slot, asks once more. Changing patterns with unsaved changes warns first. (Global settings such
  as tempo and MIDI channel still keep themselves.) Thanks to the player on the hub who asked for exactly this.
- Gone: SAVE held + keys 1-8 (go / copy), SAVE PATTERN?, the PATTERNS view, the program "save as". SAVE held + SELECT
  still dices a new sound.
- **Backup:** programs, patterns and settings to a file on your computer and back, from the browser:
  [thefirmwarehub.com/tools/obervave-backup](https://thefirmwarehub.com/tools/obervave-backup/). Asked for by
  dmochen ([#15](https://github.com/zvenson/obervave/issues/15)).
- **VIBE LINK:** the FM-1 as a controller for the VIBE FM from inside OberVave (OUTPUT page, SELECT pressed: OFF / ON /
  CONTROL). ON: OberVave plays on and its knobs, buttons and keys also go to the VIBE; CONTROL: only the controller
  (OCT- and OCT+ held: back).
- Identity `FM-1_9535`.

## 3.3.2 – 2026-11-02

- OberVave's screen, live and as big as you like, on a computer or phone with
  [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror) by Patrick F. Kellogg. Sent only while FM-1 Mirror asks for it.

## 3.3.1 – 2026-11-02

- Newer FM-1s carry another flash chip (UC25HQ80): OberVave saved to RAM only on them and refused updates. Fixed
  (thanks to Paul Nederhoed).

## 3.3 – 2026-10-31

- Fatter: **LP 24 is a real four-pole ladder** with the resonance around all four stages and a soft stage in the loop,
  so the resonance compresses instead of thinning and the bass stays.
- No hard clipping in a voice any more: the oscillator mix and the filter output go through soft stages; DRIVE goes from
  warm to fuzz. VINTAGE moves the cutoff too, each voice on its own.
- VOICE (mode, unison, detune, glide) is under EDIT after OSC 2; GLO is GLOBAL / OUTPUT.

## 3.0.1 – 2026-10-23

- Its own identity `FM-1_9530` (3.0 shared one with other firmwares, so the hub could not tell them apart).

## 3.0 – 2026-10-23

- **Four tracks** A-D on the eight voices, each its own sound, arpeggiator and sequence.
- A **mixer** (level, pan, sends to chorus, delay, reverb and drive, mute, solo, meters), **DRIVE** and a **MASTER**
  (DJ filter, drive, compressor, limiter).
- Tracks start and stop on the bar, like clips; every pattern keeps its own sounds and mix.
- Recording with a quantise per track, nudge, legato, arp takes and recorded knob moves; SYNC AUTO / INTERNAL.
- 1.5's programs, settings and patterns come over on the first start.

## 1.5.3 – 2026-10-19

- The update loader shows what it does, in the Firmware Hub's look (the idea from Skiff).

## 1.5.2 – 2026-10-19

- The FM-1's **TRS MIDI IN** jack works (through a TRS-to-DIN adapter, type A or B); the keys send on the set MIDI channel.

## 1.5.1 – 2026-10-18

- 1.5, built and signed by GitHub Actions.

## 1.5 – 2026-10-16

- 99 programs: 64 factory sounds (33-64 new), save a sound into any slot.

## 1.4.3 – 2026-10-16

- HOLD per sound: track A's and B's arpeggiators latch on their own.

## 1.4.2 – 2026-10-16

- Notes stay in time while the screen redraws (chords and CC streams no longer stumble).

## 1.4.1 – 2026-10-16

- Each sound its own arpeggiator.

## 1.4 – 2026-10-16

- Two sounds: track B can play its own program; the TRACKS view.

## 1.3.1 – 2026-10-15

- The sequencer coloured by track (A blue, B orange).

## 1.3 – 2026-10-15

- The sequencer on the full screen; patterns switched on the loop's end.

## 1.2.1 – 2026-10-13

- Held function buttons take the knobs on the GLOBAL page too.

## 1.2 – 2026-10-13

- The step sequencer (two tracks, 256 steps, chords, ratchets, chance), the click, USB-MIDI out fixed.

## 1.1 – 2026-10-13

- The first release: 8 voices, two oscillators with sync and cross-mod, 12 / 24 dB filter with the SEM-style morph,
  two envelopes, LFO, arpeggiator, chorus, delay, plate reverb, 32 programs. Do not install it: its USB-MIDI out is
  broken (1.2 fixed it).
