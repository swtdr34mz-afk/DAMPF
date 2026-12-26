# DAMPF – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 1.6
- In D4WN: a clip in BEAT that gets a sequence of its own shows its steps on the panel now. Before they were left out <!-- no-announce -->

## 1.5
- UNDO and REDO beside the name, for everything your hand changes: knobs, steps, cables and presets (Ctrl/Cmd + Z, with Shift to go forward). <!-- no-announce -->
- In D4WN, BEAT shows the steps of the layers: the machine adds pitch, chance, ratchets, timing and locks. <!-- no-announce -->

## 1.4
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.3
- The toggle switches are rebuilt as real 3D models: up, down and middle now read at a glance. <!-- no-announce -->

## 1.2
- The window opens a little smaller the first time, so it fits into small screens and FL Studio's frame. <!-- no-announce -->

## 1.1
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.5.13
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.5.12
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.5.11
- SWTD Link: in D4WN the rack shows the layers and their steps, and can play the hits itself (mode DAW)

## 0.5.10
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->

## 0.5.9
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.5.8
- Sound: more analogue - the oscillators drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble), and a new output stage keeps big chords clean: a limiter rides the level instead of clipping, a little low-end weight, shrill highs tamed, never past -3 dBFS. <!-- no-announce -->

## 0.5.7
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.5.6
- Fix: reopening the window is instant now - the drawn panel, knobs and metal parts stay ready while the plugin is loaded instead of being drawn again every time. (Thanks verstaerkermusic for the report!)

## 0.5.5
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.5.4
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.5.3
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.5.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.5.1
- Fix: in DAW SYNC the sequence now stops when the DAW stops, also right after switching from FREE; it no longer carries on in its own tempo (thanks sporysz!).
- Fix: after loading a preset, the old cables no longer stay painted on the panel until something else is redrawn (thanks sporysz!).

## 0.5.0
 New in the preset menu: DAW mode (the sequencer stays quiet, your DAW plays the layers by MIDI notes), Outs SPLIT (a layer with its own output plays only there; off = MIX: the own outputs stay silent so Logic no longer doubles them), and the General MIDI map (snare 38 plays layer 2 as well; older projects keep the old map). (Thanks Mywpmusic and Manu Mistral for the ideas!)

## 0.4.9
- New: Cmd/Ctrl-click a knob and type its value (Enter sets it, Esc or a click elsewhere cancels).

## 0.4.8
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.4.7
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.4.6
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.4.5
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.4.4
- Fix for the Mac (Logic, Morning and other DAWs): no more silence. These DAWs switch on all of DAMPF's outputs, and the layers went to the layer outs that nobody listens to. Now the main out always has every layer; the layer outs carry a copy for separate mixing (thanks Johan and Rafael for the reports!).

## 0.4.3
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.4.2
- Larger print on the panel, easier to read, also on a 1080p screen; names no longer run into their neighbours (TRIGGER / RUN / STOP / ADVANCE).

## 0.4.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.4.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.3.0
New: drag the sequence into your DAW. Beside PHONE are two keys, WAV and MIDI: grab one and drop it on a track. WAV is the sequence as you hear it (the knobs, the patch, the tempo; awake: all four layers, one full pass of their lengths together), seamless when looped; MIDI is its hits as notes at their pitch, each layer on its own channel
The dragged files are kept in your Music folder under DAMPF/Drags

## 0.2.0
New: PHONE REMOTE. Click PHONE beside the DAMPF name, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets RUN / STOP, TRIGGER, ADVANCE, PANIC, the monster (FRANKENSTEIN, BOLT held, MORPH as a big fader, MUTATE, AGE), the main knobs of all four layers and the presets - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.1.3
- Fix: no sound in DAWs that tell a plugin little or nothing about their transport (heard on the Mac, AU and VST3). With no transport at all DAMPF now runs on its own clock, as the standalone app does (RUN / STOP stops it); a DAW that plays but gives no song position now moves the sequencer on from its tempo instead of holding it on step 1.

## 0.1.2
- Fix for the Mac (no sound in the standalone app): the app now starts its sequencer by itself - there is no DAW to press play - and asks once for the microphone, as newer macOS versions require for an app with an audio input (DAMPF's NOISE/EXT channel). If you say no, DAMPF still plays; only EXT stays silent.

## 0.1.1
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.1.0
- First version: a percussion synthesizer in the spirit of the Moog DFAM and the Behringer EDGE - two VCOs with their decay envelope, 1-2 FM, hard sync, noise or external audio, a ladder filter (low or high pass) with its envelope, the VCA with fast or slow attack, the 8-step sequencer with PITCH and VELOCITY per step, TEMPO, RUN/STOP, TRIGGER, ADVANCE and a patchbay with real cables.
- The FRANKENSTEIN button: green glass that shimmers. Pressed, it wakes the monster - four layers (each a whole voice with its own sequencer, patch and out), up to 32 steps per layer with its own length, per step a chance, ratchets, micro timing and parameter locks, MORPH from A to B, MUTATE, a wave folder, through-zero FM, the filter morphing LP-BP-HP, DRIVE, the BODY resonator (membrane, plate, bell, tube), a third envelope, a curve for all envelopes, a looping envelope, AGE, a scale per layer and MIDI out.
- The BOLT: held, it shocks the monster (FM burst, ratchets, screaming filter, pitch chaos) - let go, it is gone at once.
- Living cables: drag from jack to jack; awake, each cable has an amount (+/-), a slew and a function (thru, rectify, sample & hold, comparator), and there are more jacks (EG 3, EXT IN, RANDOM, BOLT; FOLD, BODY, DRIVE, EG 3 DECAY).
- 16 presets: 8 classic (DAMPFHAMMER, KESSELPAUKE, FUNKENFLUG, ACID KOLBEN, MOTORBLOCK, SCHMIEDE, NEBELHORN, TROMMELFELL) and 8 for the monster (VIER HERZEN, BLITZABLEITER, LABOR 23, GRABESRUHE, ELEKTRODE, AUFERSTEHUNG, KNOCHENSAEGE, DACHBODENFUND); save your own.
- The panel: the classic's black face on a walnut cheek, the monster's gunmetal plate stapled onto it, each knob its own, dust and fingerprints, one lamp; photo-real toggle switches (traced like HEXENKESSEL's: nut, bushing, chrome lever) and patch jacks (polished hex nut, the sleeve's rim, the contact inside), the gunmetal scratched round every jack by years of plug tips; section zoom, the window's size kept, right-click on any control for MIDI learn, CC 74 moves the cutoff around its knob.
- VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
