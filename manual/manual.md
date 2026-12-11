<!--
manual.md - the text of the VHS Vibes user manual, in reading order.

Rebuild the PDF from the plugin folder with:      python tools/make_manual.py

What lives where
    manual.md      this file: chapters and everything that is not one control or one program
    controls.md    one entry per control      (the generator fails if a parameter has none)
    programs.md    one line per program       (the generator fails if a program has none)
    manual.css     the look

What is filled in by the generator (do not type these by hand)
    {{version}} {{controls}} {{pages}} {{programs}} {{vendor}} {{url}}
    [[toc]]                 the contents list, with page numbers
    [[controls TAPE]]       every control of that page, in screen order, with its printed name,
                            block, Q-Link, range and default (from build/params.json,
                            src/*.cpp, tools/make_skin.py, skins/Q-Links.json)
    [[programs]]            the program list, in the MPC's order
    [[switches]]            every on/off switch
    [[qlink-map]] [[program-qlinks]]                 figure and table of the SCREEN chapter
    [[screenshot TAPE | caption]]                    a page's picture, whole and unmarked
    [[pages]]                                        the table of pages and their blocks
    [[pagebreak]]

Blocks
    ::: cover / ::: chapter / ::: page NAME      "key: value" lines, closed by :::
    ::: signal                                   the signal path: Name | PAGE | remark | flags
    ::: anatomy                                  the labeled screen: region | text
    ::: note Title ... :::                       a boxed note
    ::: aside ... :::                            one cryptic line between sections

Text is a small Markdown: ## and ### headings, paragraphs, "- " and "1. " lists, | tables |,
**bold**, *italic*, `code`, ^NAME^ for a name as printed on the screen. The cryptic voice belongs in titles, epigraphs and asides. The
explanation of a control is always plain and exact.
-->

::: cover
kana: ビデオカセット　・　ａｅｓｔｈｅｔｉｃ　ｔａｐｅ　ｄｅｇｒａｄａｔｉｏｎ　・　Ｔ－１２０
manual: ＵＳＥＲ　ＭＡＮＵＡＬ　取扱説明書
line: an effect plugin for Akai MPC standalone hardware, by {{vendor}}
epigraph: You found this tape in a box with no label. Somebody recorded over it, twice. The picture is gone. The sound stayed. It is not the sound that went in.
:::

::: chapter
id: contents
title: ＣＯＮＴＥＮＴＳ
jp: 目次
word: INDEX
epigraph: Fast forward to the part you came for.
toc: -
:::

[[toc]]

::: chapter
id: play
title: ＰＬＡＹ
jp: 再生
word: PLAY
toc: What it is
epigraph: Press it. What comes back is almost your song.
:::

**VHS Vibes makes clean audio sound like it lived on a video cassette.** Put it on a track and the pitch starts to swim, the highs soften, the hiss comes up in the quiet parts and, if you let it, the machine loses the tape for a moment and finds it again.

- An insert effect, stereo in, stereo out, for Akai MPC standalone hardware.
- {{controls}} controls on {{pages}} pages, {{programs}} built-in programs.
- A hot pink cassette on the MPC's screen, with reels that turn when sound passes. With **Visual Vibes** on, the picture shows what the sound is doing. With **GPU Vibes** on, the MPC's GPU draws it live.
- The plugin synthesizes every noise: no samples, nothing to load.
- Much of it comes from published figures: the VHS linear track and its head out of line (Azimuth), the FM sound of the Hi-Fi track, the noise reduction of early stereo decks, four period microphones and the record level control of an early VHS deck. With **Hysteresis** on, the VHS tape records through a Preisach model of how tape records. The chapter ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ opens them all up.
- This manual describes version {{version}}.

[[screenshot TAPE | The first of the five pages, as the MPC shows it.]]

::: chapter
id: insert
title: ＩＮＳＥＲＴ　ＴＡＰＥ
jp: 挿入
word: INSERT
toc: Install and first sound
epigraph: The machine takes the tape out of your hand. It has done this before.
:::

## Install

VHS Vibes needs **MPC OS 3.10.1 or later**.

1. Take the zip from the Releases page of the project: `{{url}}/releases`
2. Copy the folder `{{vendor}} - VST - VHS Vibes` into a folder named `VST2 Plugins` at the top of a USB drive, an SD card or the MPC's internal drive.
3. On the MPC open **Preferences > Enhancements (Beta)** and switch on both **Enable Enhancements** and **External Plugin Support**.
4. Restart the MPC.
5. VHS Vibes is in the plugin browser under **External Plugins**.

`INSTALL.txt` in the zip has the same steps.

## First sound

1. Load VHS Vibes as an insert effect on a track and play something through it.
2. It opens on **Home Recording**: a family tape in good shape, with gentle wobble, some hiss and a level control that rides a little.
3. You hear hiss and hum even when nothing plays. That is the tape. The **Power** switch on the NOISE page turns it off.
4. Step through the programs to hear what the machine can do. The chapter ＴＡＰＥＳ　ＩＮ　ＴＨＥ　ＢＯＸ lists them.
5. To build a sound from scratch, choose **Init**: a blank tape that passes the sound through unchanged. Then turn up one thing at a time.
6. If the effect is too much, turn **Mix** down on the TAPE page to let the untouched input back in, or start from **Subtle Glue**.

::: chapter
id: screen
title: ＳＣＲＥＥＮ
jp: スクリーン
word: SCREEN
toc: How the screen and the Q-Links are organized
epigraph: A cassette with a window. Behind the window, two wheels and all the time in the world.
:::

## The five pages

[[pages]]

## The cassette

Every page is the same cassette with a different set of controls on its face. The screens in this manual show every control at its default.

::: anatomy
label | **Title label.** The name of the plugin.
window | **Reel window.** The two reels turn while sound passes.
sticker | **Page sticker.** The name of the page, its number out of five, the sun and the grid.
panel | **Face label.** The dark panel that carries the controls: two rows of eight places.
block | **A block.** Four places under one title. One block is one Q-Link group.
caption | **The name of a control**, printed above it.
value | **The value window** under a knob shows the current value.
:::

There are three kinds of control:

| On screen | What it is | How it reads |
|---|---|---|
| A knob with a window under it | A continuous value | The window shows the value with its unit, for example `25 %` or `9.0 kHz`. |
| A pill that says ON or OFF | A switch | Lit pink when on. |
| Two, three or four buttons | A selector | The lit button is the current choice. |

The name printed above a control is sometimes shorter than the name the MPC uses for it elsewhere, for example in automation: the knob printed ^RATE^ in the FLUTTER block is the parameter `Flut Rate`. This manual gives both.

**Type** on the TAPE page recolors the controls it works with. On VHS they turn mint green, on Hi-Fi sunset orange, on whichever page they are, and the lit Type button wears the same shade. The **Azimuth** knob and the **Hysteresis** switch on the DECK page appear only while Type is VHS. The **Vibe Look** selector takes the place of the Visual Vibes switch while **GPU Vibes** is on.

## The Q-Links

Each block of four controls is one Q-Link group. **Touch a control and the four Q-Link knobs follow its block**, left to right. The MPC marks the selected block with a Q in its top left corner, which is why the block titles start a little to the right. In a block with fewer than four controls, the spare Q-Links do nothing.

[[qlink-map]]

## The Q-Links in Program mode

In the MPC's Program Q-Link mode the sixteen Q-Links do not follow the page. They hold this fixed set:

[[program-qlinks]]

## It moves

The two reels turn while sound comes in or the song is playing, coast to a stop about two seconds after, and lurch with the wobble. The neon grid on the page sticker rolls with them, and the sun glows with the output level. The **Animation** switch on the DECK page turns all movement off.

## The picture shows the sound

With **Visual Vibes** on (DECK page, GLOBAL block), the picture on the page sticker plays like a worn video tape of what the plugin is doing:

| On the picture | What moves it |
|---|---|
| The sun takes the Type's shade: pink for Simple, mint for VHS, orange for Hi-Fi | Type |
| Snow, in four strengths | the hiss as you hear it; in Hi-Fi it rises as the Carrier comes down |
| A strip of noise along the bottom, in three strengths | Head Buzz |
| A white streak for a moment | each dropout |
| A band of noise rolling up the picture | the tracking lost: Tracking in Simple and VHS, every fall to the linear track in Hi-Fi |
| The grid bends, in three steps | the four wobble depths together (WOBBLE's power off straightens it) |
| A haze, in five steps | Hi Cut below 7 kHz, thickest at 1 kHz |

Visual Vibes is off in a new instance and in a project from an older version. It needs **Animation** on. Neither switch changes the sound, and choosing a program changes neither.

Seven read-only parameters drive the movement and the picture: **Reel**, **Level**, **Snow**, **Head**, **Streak**, **Grid** and **Haze**. The plugin updates them up to 20 times a second. They are not settings and you cannot automate them; leave them alone.

## GPU Vibes: the picture drawn live

**GPU Vibes** (DECK page, GLOBAL block) is experimental and off in a new instance. With it on, the MPC's GPU draws the picture on the page sticker itself, 30 times a second. The sun, the grid and the tape wear are no longer film strips: the GPU computes them for every frame, so nothing moves in steps and no pattern repeats.

- **Vibe Look** takes the place of the Visual Vibes switch while GPU Vibes is on. The picture then always shows the sound, whatever Visual Vibes was set to.
- **Animation** stays the master switch. With it off the GPU draws one clean, still picture.
- With no sound, no hiss and the reels stopped, the picture slows to 5 frames a second and then rests until something moves again.
- GPU Vibes never changes the sound. Choosing a program changes neither it nor Vibe Look, and the host cannot automate them.

| Vibe Look | The picture |
|---|---|
| **Sunset Drive** | The sticker's own scene, in the same place: sun stripes that move, the sun mirrored in the floor, mountains that follow the spectrum, stars that twinkle. |
| **Neon City** | Night. A larger sun behind a skyline whose buildings follow the spectrum, windows that flicker with the highs, a wet road that mirrors the sun and the city. |
| **Worn Tape** | The grid rises into valley walls in mint and purple, and the sun splits into slices that jump on the hits. This look brings wear of its own: line jitter, color bleed, scan lines, a long afterglow and some snow. |

Everything in the Visual Vibes table above is there, without steps:

| On the picture | How GPU Vibes draws it |
|---|---|
| The sun's shade | The Type's three colors, also in the halo, the horizon glow and the reflection |
| Snow | Any strength, a new grain every frame |
| The head strip | Any height; it pulls the picture's own bottom rows sideways |
| A dropout | New streaks each time, fading over about a sixth of a second |
| The tracking band | Rolls up smoothly and tears the picture inside it |
| The grid's bend | Any size, and further than the film strips go |
| The haze | Any strength; the picture softens with it |

And it follows the music and many more controls:

| On the picture | What moves it |
|---|---|
| The sun swells and the grid lines brighten | the lows, 30 to 150 Hz |
| A ring of light runs down the grid toward you | each hit in the lows |
| The ridge line glows | the mids |
| Stars twinkle, city windows flicker | the highs, above 2 kHz |
| Mountains, buildings or valley walls rise and fall | the spectrum, 40 Hz to 11 kHz in 16 bands |
| Glow around bright parts; the sun burns toward white | Drive |
| Warm and dim, or cool and bright | Tilt |
| Softness | Slew, Hi Cut (WOBBLE page) |
| The sun's level pumps less and sits higher | Comp |
| Hotter colors | Lo Sat (with VIBE's power on) |
| Color bleeds sideways | Hi Sat (with VIBE's power on) |
| The whole picture bends slowly and ripples fast | Warp, Wow, Flutter and Flutter 2, at the speeds of Warp Rate, Wow Rate and Flut Rate, lumpy with Shape |
| Each line jitters sideways | Scrape |
| Colored fringes | Azimuth |
| A soft dark bar drifting up | Hum |
| Two thin noisy bars | Buzz |
| Short white dashes | Crackle, at the rate of its clicks |
| A fine diagonal pattern | Whistle |
| The picture ducks at each hit and creeps back; more snow in quiet passages | AGC, from the gain it gives the sound |
| The picture fades and loses color, then returns | Drift, from the gain it gives the sound |
| Sharper edges on Rec, softer on Play | B-Type NR |
| A ghost image that drifts in and out | Chorus, as strong as its Mix |
| Viewfinder corners and a blinking record light | Mic |
| Black and white | Mono |
| The clean scene shows through | Mix below 100 % |
| A pause bar tears across the picture | the reels coasting to a stop |

Hum, Buzz, Whistle and Crackle follow **Noise** and the NOISE page's power switch as they do in the sound. AGC and Drift follow **Deck Power**.

**How it gets on the screen.** GPU Vibes draws straight to the screen from inside the MPC app, by a route Akai does not document. The plugin loads the MPC's own graphics library, draws four passes of OpenGL ES 3 at 332 x 182 pixels on a thread of its own, and shows the result on a spare layer of the screen, over a black rectangle in the skin. The audio thread only hands that thread a few values and a short ring of its output.

- **If it cannot start**, the switch turns itself off and the film strips return. That happens when the MPC gives it no GPU or no free screen layer.
- **Save first.** The drawing code runs inside the MPC app, so a fault in it can take the app down with your unsaved work.
- **Several instances** each draw their own picture. The read-only parameter **Screen Tag** tells them apart; the plugin sets it itself.
- **To keep it off**, put an empty file named `vhs_vibes_gpu.off` in the plugin's folder.

::: chapter
id: path
title: ＳＩＧＮＡＬ　ＰＡＴＨ
jp: 信号経路
word: PATH
toc: The signal path as a diagram
epigraph: A copy of a copy wobbles twice.
:::

The sound goes through the machine in this order. Each box is one stage; its color says which page its controls are on.

::: signal
Noise | NOISE | if Position is Pre | optional
Chorus | INPUT | modulated delay |
Mic | INPUT | period microphone |
AGC | DECK | level control, seconds |
Tilt | TAPE | lows against highs |
NR record | DECK | lifts quiet highs |
Drive | TAPE | preamp soft clip | hq
Slew | TAPE | rate limit | hq
Comp | TAPE | compressor | hq
Vibe | TAPE | Simple, VHS or Hi-Fi | hq
Hi Cut | TAPE | 4-pole lowpass |
Wobble 1 | WOBBLE | Warp, Flutter, Scrape |
Noise | NOISE | if Position is Post | optional
Wobble 2 | WOBBLE | Wow, Flutter |
Lo Cut, Hi Cut | WOBBLE | the FILTER block |
Drift | DECK | comes and goes |
Tracking | DECK | static, backup track |
Head Buzz | NOISE | holds the signal |
Whistle | NOISE | 15.7 kHz |
Dropouts | TAPE | short dips |
NR playback | DECK | cuts quiet highs |
Mono | TAPE | sums left and right |
Mix | TAPE | dry / wet |
Output | TAPE | level |
:::

## What the order means

- **Noise has two doors.** On Pre the noise goes in at the very start and is compressed, clipped and wobbled with the music. On Post it comes in after the first wobble and stays clean.
- **The stages marked HQ are the ones that distort.** With the HQ switch on they run at twice the sample rate.
- **Two wobbles.** Wobble 1 is the tape. Wobble 2 is the tape after one more copy, with its own two filters behind it.
- **The Whistle comes late**, after every filter and both wobbles, so it never wavers. Dropouts dip it with the rest of the sound, unless the NR playback side is on: then it comes after that, at the very end.
- **NR is in two halves.** The record side sits between Tilt and Drive, the playback side just before Mono. Everything between them is the tape, and whatever the tape does there makes the playback side mistrack.
- **Breathing is not a stage.** It makes the hiss rise and fall with the signal and holds the head buzz down in the pauses.
- **Hysteresis and Azimuth sit inside the VHS stage.** Hysteresis replaces its tape curve, after the record level and the pre-emphasis and before the de-emphasis. Azimuth comes between the tape and the playback head, so the B-Type NR playback side hears what the tilted head lost.
- **Hi-Fi gathers the deck's faults into one place.** With Type on Hi-Fi and VIBE's power on, the Hi-Fi track in the Vibe box makes the hiss, crackle, head buzz, breathing, tracking, drift and dropouts itself, and their own boxes further down rest. B-Type NR rests too.
- **Mix blends the untouched input back in** at the end, delayed to line up with the tape path.

::: page TAPE
toc: Preamp, output and the VIBE stage
epigraph: What the tape did to the sound.
:::

[[controls TAPE]]

[[pagebreak]]

## The three knobs that change their name

The **Type** switch in the VIBE block (three stacked buttons: SIMPLE, VHS and HI-FI) changes what the VIBE stage is, and with it what three of its knobs do.

| Knob | Type = Simple | Type = VHS | Type = Hi-Fi |
|---|---|---|---|
| ^SPLIT^ | **Split**: where the sound divides into a low band and a high band | **Bias**: how well the deck is set up for the tape | **Cal**: whether playback is set to the record level |
| ^LO SAT^ | **Lo Sat**: how hard the low band is clipped | **Rec Level**: how hard the tape is driven | **Rec Level**: how hard the sound meets the Hi-Fi track's ceiling |
| ^HI SAT^ | **Hi Sat**: how hard the high band is clipped | **Tape Speed**: SP, LP or EP | **Carrier**: how strong the FM signal off the tape is |
| ^LOWS^ | Level of the low band into its clipper | Trims the result below 1 kHz | Trims the result below 1 kHz |
| ^HIGHS^ | Level of the high band into its clipper | Trims the result above 1 kHz | Trims the result above 1 kHz |

- **The captions, read-outs and colors change** with the Type, so you can see what each knob does now and which controls the mode has taken. Each knob's entry above gives its read-outs in every Type.
- **The knobs stay.** They are the same knobs on the same Q-Links, and the MPC still lists them as Split, Lo Sat and Hi Sat (the Type switch as Sat Type, VIBE's power switch as Saturator).
- **SP Tape** and **EP Tape** show the VHS model at its two speeds. Every program whose name begins with VHS uses it too.
- **Hi-Fi** does not saturate at all: it stays clean up to a hard ceiling. What gives it away is everything around the sound, below.

### What Hi-Fi takes over

With Type on Hi-Fi and VIBE's power on, seven controls on other pages stop driving their own stages and drive the Hi-Fi track instead. They keep their names and places, and turn orange.

| Control | Page | In Hi-Fi |
|---|---|---|
| ^HISS^ | NOISE | The FM channel's noise. It rises and falls with the music by itself. 9 % at Master 0.0 dB is a real deck's. |
| ^CRACKLE^ | NOISE | How many clicks: how close the deck sits to the point where the FM signal breaks up. It does not move with Carrier. |
| ^HEAD BUZZ^ | NOISE | How badly the deck hides the switch from one head to the other. 0 % hides it as a deck does. |
| ^BREATHING^ | DECK | The tape played on another deck, whose playback side follows the sound its own way: it pumps. |
| ^TRACKING^ | DECK | One head reading weaker, and dips of the signal, one to eight head passes long. |
| ^DRIFT^ | DECK | The signal's strength wandering slowly, up to 22 dB. |
| ^DROPOUTS^ | TAPE | Short losses of the signal: bursts of noise and clicks, holds, falls to the linear track. |

**B-Type NR** does nothing: it belongs to the linear track.

NOISE's power and Master still work on Hiss, Crackle and Head Buzz, and **Deck Power** still switches Breathing, Tracking and Drift. With VIBE's power off, all seven are their own again, and Hi-Fi sounds exactly as Simple does with VIBE's power off.

### The fall to the linear track

Every Hi-Fi tape also carries the mono linear track along its edge. When the FM signal gets too weak (a dip, a dropout, a low Carrier), the deck crossfades to it. The sound goes duller, 3 dB quieter and mono, with a hiss of its own, set by Hiss and twice as loud as the other Types' hiss.

The Hi-Fi sound comes back about a quarter of a second after the signal does, so each fall is a short dull, hissy patch. When the signal is lost deeper still, the deck holds the sound for a moment, fading toward silence. For fewer falls, raise **Carrier**, or lower Tracking, Drift or Dropouts.

::: note Where the two tape models come from
**VHS** is built on the published figures of the VHS linear track: its tape speeds, its pre-emphasis, its reference level and its 3 % distortion at that level. Driven hard, it clips highs it has just lifted, and without HQ part of that folds back into the band, so keep HQ on. **Hi-Fi** is a real Hi-Fi deck's machinery, from the chips' datasheets, driven far out of spec. The chapter ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ has how both work, what they measure and what is estimated.
:::

::: page WOBBLE
toc: Two pitch wobbles, scrape and two filters
epigraph: The motor is tired.
:::

[[controls WOBBLE]]

::: page NOISE
toc: Hum, buzz, hiss, crackle and the whistle
epigraph: Everything the tape adds when nobody is talking.
:::

[[controls NOISE]]

## Noise and silence

- The effect makes noise even with no input. For a silent background, switch NOISE's power off or turn Master down to off.
- With Position on Pre and Comp or AGC turned up, the noise swells whenever the music stops. A real recorder's level control does the same. If it is too much, turn Master down or set Position to Post.
- A Modeled microphone adds its own noise: the capsule's hiss, or the phone line's. NOISE's power silences it; Master does not change it.

::: page INPUT
toc: Chorus and microphone
epigraph: What it was recorded through.
:::

[[controls INPUT]]

## The microphones: Simple and Modeled

The Mic plays the sound into a period microphone before the recorder hears it, as if it had been re-recorded through one. **Mic Type** picks one of four: Camcorder, Dynamic, Phone or Boombox. **Mic Model** picks the set: Simple or Modeled.

### Simple

Each type is one fixed tone curve, in stereo, with no noise and no level control of its own. Projects saved before 1.6 open on Simple, and so do the five older programs with the Mic on.

| Type | The curve |
|---|---|
| ^CAMCORDER^ | 180 Hz to 7.5 kHz, a 5 dB peak at 3.2 kHz |
| ^DYNAMIC^ | 90 Hz to 12 kHz, a 4 dB peak at 5 kHz |
| ^PHONE^ | 350 Hz to 3.4 kHz, a 6 dB peak at 1.8 kHz |
| ^BOOMBOX^ | 120 Hz to 6 kHz, a 4 dB peak at 900 Hz |

### Modeled

Each type is a model of one kind of microphone people recorded through in the 1980s, built from its published figures: the response, how it overloads, how much it hisses, and for the Camcorder and the Boombox the level control of the recorder it sat in. A new instance starts on Modeled, and the five programs named Mic - ... use it. The Camcorder, the Phone and the Boombox are mono, as the originals were; the Dynamic is stereo.

| Type | Its sound | Loud, quiet and the pauses |
|---|---|---|
| ^CAMCORDER^ | A camcorder's built-in microphone, across the room: it hears the source 16 dB quieter. A low cut near 50 Hz and a soft top. | Its level control holds everything from 61 to 83 dB SPL at the microphone within 1.2 dB of one level; louder than that, loud sounds and sudden onsets crunch. After a loud passage the gain comes back in about 2.5 seconds, and the hiss in the pause rises with it. After a sound louder than its range it stays down longer, ten seconds or more. |
| ^DYNAMIC^ | The Shure 515 moving-coil stage microphone: a gentle low cut (8 dB down at 100 Hz), a 5 dB presence peak at 5 kHz, a smaller one at 8 kHz, falling away above 10 kHz. | No level control: Mic Gain is a plain level. |
| ^PHONE^ | CCITT P.48, the reference telephone of the phone companies' standards body: 300 Hz to 3.4 kHz with steep edges, a carbon microphone's grit, the line's faint noise. | No level control, but the carbon grows less sensitive as the sound gets quieter, so quiet words come through weaker still. |
| ^BOOMBOX^ | A radio cassette's built-in microphone, its level control and its tape: 50 Hz to 10 kHz, with hiss. | The level control turns everything from a whisper to a shout into nearly one level. After a loud passage the gain comes back over about seven seconds, and the hiss, the room and every quiet sound come up with it. |

The chapter ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ has the sources, the measurements and every estimate.

::: page DECK
toc: The machine's faults, Hysteresis, B-Type NR and HQ
epigraph: The tape got older. So did the machine.
:::

The machine's own faults. Each does something no other control can.

[[controls DECK]]

## B-Type NR: the four positions

NR is B-type noise reduction. The record side lifts quiet highs by up to 10 dB; the playback side cuts them again, and the hiss with them. Loud sounds pass untouched. The switch picks which sides are in.

| Position | The tape was | What you hear |
|---|---|---|
| ^OFF^ | recorded without, played without | No noise reduction. |
| ^REC^ | recorded with it, played without | Bright, airy, a little squashed, all the hiss. |
| ^PLAY^ | recorded without, played with it | Dull, the highs ducking in quiet passages. |
| ^ON^ | recorded with it, played with it | On a clean tape it only removes hiss. The more the tape has lost in between (Hi Cut, Slew, Dropouts, Drift), the more the playback side mistracks, and the duller and more unsteady the top end gets. |

Wrong Switch uses ^REC^ and Stereo Rental ^ON^; NR - Fuzz In The Gaps and NR - Blown Encoder use ^REC^ with the clipper below. The chapter ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ takes the circuit apart.

## NR Clipper: grit in the side chain

^CLIPPER^ sits beside the NR switch. It is a clipper on the NR side chain: the control path that decides how much the NR lifts and cuts. The audio itself does not pass through it. The clipper is a pair of silicon diodes, on the record side and the playback side alike.

| Setting | What it does |
|---|---|
| 0 % | Clean. The diodes only catch sudden jumps, as the chips do; a steady tone passes untouched. A new instance starts here. |
| 50 % | The amount of every version before 1.8. A project saved with an older version loads here. |
| Above 50 % | It drives the diodes hard, up to 30 times at 100 %. Quiet passages get dirty first, then loud ones too, and the sound gets brighter and louder. |

Because it works on the side chain, the grit follows the music: it shows mostly on and around quiet passages, where the NR does the most, and changes with what goes in. It does nothing while NR is ^OFF^, or in Hi-Fi, where the plugin ignores NR.

NR - Fuzz In The Gaps uses 80 % and NR - Blown Encoder 100 %. Wrong Switch and Stereo Rental sit at 50 %, their old sound; every other program is at 0 %.

## Hysteresis: the tape's memory

The LINEAR block holds **Hysteresis** while Type is VHS; it needs VIBE's power on. Off, the VHS tape is the fixed tape curve. On, the tape records through a Preisach model of AC-biased recording (see ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ). It models how tape records in general; no particular tape or deck stands behind it.

With it on, ^BIAS^ is a real bias control, from a quarter of the right bias at the bottom to one and a half times it at the top. "right" is the bias the tape is set up for.

| Bias | What you hear |
|---|---|
| Too little | Distortion, a gate-like loss of quiet sounds and a brighter top. Near the bottom a quiet tone hardly records at all, and reverb tails vanish into the hiss. |
| Right | The tape as it is meant to run: about 3 % distortion at reference level, as with the tape curve. |
| Too much | Duller and cleaner. |

- ^TAPE SPEED^ changes the result: below half way the tape records as at SP, from there as at EP, and the change glides over about 10 ms. ^REC LEVEL^, the emphasis and the top of the band work as they do without it.
- It costs CPU, which is what the small bar on the ON button says: on an MPC One+ about 6.5 % of one core, against about 2.9 % with it off.
- The sound comes about 1 ms (41.5 samples) later. The plugin reports that to the host and delays the dry signal for Mix to match.
- Switching it crossfades over 10 ms.
- The six programs from VHS - Factory Aligned to VHS - Six Hour Starved use it. Every other program, a new instance and a project from an older version have it off.

## Azimuth: a tape from another deck

The ALIGNMENT block holds **Azimuth** while Type is VHS. It tilts the playback head of the linear track against the recording, from 0' to 60' (minutes of arc).

The treble cancels across the tilted head: first the very top dulls, then the top end turns hollow and notched and swishes as the tape wanders. The knob is fine at the bottom, where real tapes live: a tape from another deck is 3' to 8' off (22 to 37 % of the knob), and 60' is a head knocked out of line.

| Tilt | Knob | SP: 3 dB down / first notch | EP: 3 dB down / first notch |
|---|---|---|---|
| 3.75' | 25 % | 13.5 kHz / 30.6 kHz | 4.5 kHz / 10.2 kHz |
| 7.5' | 35 % | 6.8 kHz / 15.3 kHz | 2.3 kHz / 5.1 kHz |
| 15' | 50 % | 3.4 kHz / 7.6 kHz | 1.1 kHz / 2.5 kHz |
| 60' | 100 % | 850 Hz / 1.9 kHz | 280 Hz / 640 Hz |

- EP is three times as touchy as SP, because the tape runs three times slower.
- With B-Type NR on ^ON^ the loss grows: the decoder takes the dulled highs for quieter ones and cuts them further.
- At 0', where it rests, it is not there at all. Outside VHS it does nothing.
- VHS - Borrowed Tape and VHS - Wrong Deck EP use it.

## HQ

HQ runs the stages that distort at twice the sample rate: Drive, Slew, Comp, the VIBE stage, the modeled Camcorder, Phone and Boombox microphones, and the record side of B-Type NR. Hysteresis always runs at twice the rate, HQ or not.

- **Off:** bright sounds that hit those stages fold back into the midrange as tones that were never played.
- **On:** that is gone for highs at ordinary levels. The clippers (Drive, the Simple saturator, the Hi-Fi limiter, the VHS tape curve, Slew, B-Type NR and the Phone microphone) also smooth each step they take, so even a full-level high tone they square off folds back less, and their harmonics keep their level.
- On takes more CPU. Switching it fades the sound out and back in.
- HQ is on in a new instance. Choosing a program does not change it.
- If the MPC runs short of CPU, switch Hysteresis or HQ off. Animation off also saves the work of updating the screen.

::: chapter
id: inside
title: ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ
jp: 内部
word: INSIDE
toc: How the VHS and Hi-Fi tracks, Hysteresis, Azimuth, B-Type NR, the microphones and the AGC are modeled
epigraph: Somebody took the lid off and wrote down what was there.
:::

Six parts of VHS Vibes are built from what was published about the machines: a format's own figures, a tape recording handbook's formula, the datasheets of the chips inside Hi-Fi decks, a chip's circuit diagram, the datasheets, standards and measurements behind four microphones, and a deck's service manual. A seventh, Hysteresis, is a physical model of how tape records. This chapter says what each is made of, what was measured, and what had to be estimated.

## The tape itself: Type = VHS

A VHS deck without Hi-Fi records its sound on a thin track along the edge of the tape, the linear track. The tape crawls past the head at 33 mm a second, slower than an audio cassette, on a coating made for pictures. **Type = VHS** is a model of what that track does to sound.

### The figures it is built on

| Figure | Value | Where it is from |
|---|---|---|
| Tape speed, SP | 33.35 mm/s | Audio Engineering Society tutorial on videotape duplication, table of audio recording formats, column VHS |
| Record pre-emphasis | 120 microseconds: the highs are lifted 6 dB per octave from 1.33 kHz | the same table |
| Reference level | 100 nWb/m, taken here as -8 dBFS | the same table |
| Distortion | 3 % third harmonic at reference level | the same table |
| Top of the band, SP | about 10 kHz | the same tutorial |
| Bias | too much sounds dull, too little bright and distorted | the same tutorial |
| Tape speed, EP | 11.12 mm/s | deck specification sheets |
| Top of the band, EP | 4 to 6 kHz | deck specification sheets |

The fourth line is the heart of it. An audio cassette reaches 3 % distortion 7 dB above its reference level and a studio machine 10 dB above. The VHS linear track is there at reference level. It has no headroom at all.

### What happens to the sound, step by step

1. **Record level.** ^REC LEVEL^ makes the sound louder or quieter, from 10 dB under to 8 dB over the deck's reference level.
2. **Pre-emphasis.** The highs are lifted, as the format prescribes, before they reach the tape. In SP the lift starts at 1.33 kHz; a 5 kHz sound arrives at the tape about 11 dB hotter than a bass note of the same level.
3. **The tape.** A smooth curve that bends more the harder it is driven and goes level at its ceiling. Its shape gives a tone at reference level 3 % third harmonic.
4. **De-emphasis.** The playback side cuts the highs again, by exactly what step 2 lifted.
5. **Playback level.** Playback takes off again whatever step 1 added, so the knob sets how hard the tape is driven and leaves the level of the result where it was.
6. **The top of the band.** A gentle roll-off, 3 dB down at 10 kHz in SP and at 4.5 kHz in EP.
7. **Bias.** A shelf that brightens or dulls the highs, depending on ^BIAS^.

### Why the highs go first

Steps 2 and 4 are exact opposites. For a quiet sound the tape in between is a straight line, so the two cancel and the sound comes back as it went in. A loud sound meets the curve with its highs already lifted. They hit the ceiling first; the lows pass under it. Step 4 then lowers what is left of them. So the louder the music, the more top it loses, while bass and voice stay.

At the slow speed everything happens at a third of the frequency: the lift starts at 440 Hz, so in EP even the midrange runs out of tape.

### What comes out, measured

| Test | Result |
|---|---|
| A quiet sound (-40 dB), SP | unchanged at 100 Hz, 0.05 dB down at 1 kHz, 3 dB down at 10 kHz |
| A quiet sound (-40 dB), EP | unchanged at 100 Hz, 3 dB down at 4.5 kHz |
| 441 Hz at reference level, Rec Level 0 dB | 3.0 % third harmonic |
| The same tone 10 dB under reference | 0.3 % |
| The same tone recorded 8 dB over | 12 %, and it comes back 4.8 dB quieter |
| 10 dB under reference, SP | 441 Hz loses 0.1 dB, 7 kHz loses 2.5 dB |
| 2.5 kHz, 10 dB under reference | SP loses 0.5 dB, EP 2.3 dB |
| A low tone 4 dB under reference | 4.7 % with too little bias, 1.3 % with the bias right |
| 6 kHz played quietly | 0.6 dB up with too little bias, 5.4 dB down with too much |

### The three knobs, in the model's terms

- ^REC LEVEL^ is step 1. At 0 dB a tone at -8 dBFS sits exactly at the deck's reference level.
- ^TAPE SPEED^ moves steps 2, 4 and 6 together, from SP through LP to EP.
- ^BIAS^ at "right" does nothing. Toward too little, the tape's ceiling drops by up to 6 dB and the highs come up by up to 3 dB: bright and gritty. Toward too much, the highs lose headroom sooner and are cut by up to 6 dB: dull. With Hysteresis on, step 3 and this shelf give way to the recorder of the next section, which makes the effects of the bias itself.

### What is estimated

No figures were found for EP's equalization or headroom; the model treats it as SP at a third of every frequency. Also estimated: that the lift of step 2 levels off 20 dB up, the shape of the curve beyond the 3 % point, and the sizes of the bias effects. There is no head bump: at these tape speeds it lies below 20 Hz.

::: note Hear it
Load **SP Tape** and play something with cymbals and a bass line. Turn ^REC LEVEL^ up: the cymbals soften and sink, the bass stays where it was. Now turn ^TAPE SPEED^ to EP and listen to the voice go the same way. Keep **HQ** on while you do.
:::

::: aside
Made for pictures. It carried the music anyway.
:::

[[pagebreak]]

## The tape's memory: Hysteresis

The tape curve above is a fixed bend: the same level in always gives the same level out. Real tape has memory. Its coating is a crowd of tiny magnetic particles, each of which flips at a field of its own and stays flipped, so what a particle keeps depends on the fields it has already seen. A recorder works around that with **bias**: a strong, very high tone added to the sound, which swings the particles back and forth as the tape passes the head and fades out as the tape leaves it, leaving behind a magnetization that follows the sound. How well that works depends on how strong the bias is. **Hysteresis** on is a model of that process: how tape records in general, with no particular tape or deck behind it.

### The model

- **The particles.** A Preisach model describes them: each particle has a switching field and an interaction field, spread around the coating's coercivity.
- **The recording.** Each bit of tape arrives erased, crosses the field of the record head once, with the sound and the bias carrier together, and freezes as it leaves. The bias is simulated as the real carrier, at 62.5 kHz, through a 1.5 µm head gap.
- **The depth.** The coating, 3.5 µm thick, is simulated at 12 depths, each with the weaker field that reaches it. For playback they are merged into three groups, each with its own delay and playback response.
- **Offline.** That simulation is far too heavy to run live. It ran in advance for 15 bias settings from 25 to 150 % of right, for SP and for EP, and the plugin stores its results as tables: for each group, what the tape keeps for each record field.
- **In the plugin.** The sound, with ^REC LEVEL^ and the pre-emphasis applied, is taken to twice the sample rate. Each group reads its table with anti-aliasing (it reads the table's integral and averages the curve between samples, so the steps between them do not fold back), passes its playback response, and the three are added. A correction fitted to the simulation then takes off the highs the head's own field erases when it is driven hard. De-emphasis and the top of the band follow as without Hysteresis.

There is no live hysteretic state. The memory is in the simulation, and the tables hold its results: the plugin looks up what the simulated tape kept and holds no magnetization of its own as it plays. Between the 15 bias settings it blends the two nearest tables; a moving ^BIAS^ knob glides, the whole range in half a second at most.

### What happens as the bias changes

- **Right** follows a common rule: the bias at which a 6.3 kHz tone at -20 dB, in SP, has fallen 2 dB past its peak. There a 441 Hz tone at reference level comes out with 3 % third harmonic, the format's figure.
- **Too little.** The bias no longer swings the particles hard enough. A quiet sound fails to flip them and hardly records: a dead zone that acts like a gate. The curve bends sooner, with odd harmonics, and the weaker bias erases less of the highs, so the top is brighter.
- **Too much.** The bias swamps the signal near the gap and partly erases the highs it has just written: duller, and cleaner.
- **SP and EP** have their own tables: at EP every tone is written onto a third as much tape, and the tape records it differently.

### What comes out, measured

The recorder at right bias, SP, through the record and playback emphasis. Gain is level out against level in.

| Tone | Level against reference | Gain | Third harmonic | Fifth harmonic |
|---|---|---|---|---|
| 441 Hz | -20 dB | +0.01 dB | 0.079 % | 0.005 % |
| 441 Hz | 0 dB | -0.71 dB | 2.93 % | 0.017 % |
| 441 Hz | +8 dB | -4.12 dB | 11.4 % | 2.08 % |
| 1 kHz | 0 dB | -1.13 dB | 2.95 % | 0.096 % |

- In the whole plugin, at reference level: 441 Hz -0.74 dB and 2.91 %, 1 kHz -1.20 dB and 2.82 %; the same with HQ on within 0.05 dB.
- ^BIAS^ swept from bottom to top in half a second under a 1 kHz tone at reference level: nothing new rises above -82 dBFS.
- At the bottom of the knob, a 1 kHz tone under about -30 dBFS comes out some 33 dB down; by -10 dBFS it records.
- Silence stays silent, and a tone and its negative come out as each other's negative.

Against the offline simulation, tones from 100 Hz to 10 kHz and -20 to +6 dB against reference, the output level is off by at most / on average:

| Speed | 25 % | 50 % | Right | 150 % |
|---|---|---|---|---|
| SP | 7.4 / 2.3 dB | 1.8 / 0.6 dB | 0.3 / 0.14 dB | 1.3 / 0.4 dB |
| EP | 8.7 / 3.4 dB | 1.8 / 0.7 dB | 1.4 / 0.4 dB | 2.3 / 0.9 dB |

### What is estimated

- **The tape itself.** The coating's thickness, the spread of its particles' switching fields, the head gap and its spacing from the tape, and the bias frequency are chosen figures for a generic tape.
- **Right bias** comes from the setup rule above, and the level from the format's 3 % at reference level.
- **The correction** for the highs the head erases is fitted to the simulation.
- **Held still.** The tables assume the sound holds still while a bit of tape freezes. That is exact for slow sound. Well below right bias it makes the single harmonics less exact than the overall level: their error against the simulation is 5 to 8 dB on average at 25 to 50 % of right, about 1 dB at right bias.
- All the figures above compare the plugin with the simulation, on steady tones.

::: note Hear it
Load **VHS - Factory Aligned** and play something with quiet passages and reverb. Turn ^BIAS^ slowly down: the top brightens, grit comes in, and then the quiet parts start to break up and drop out. Load **VHS - Whisper Gate** for the bottom of the knob, then **VHS - Six Hour Starved** for the same fault at EP. Switch ^HYSTERESIS^ off and on to compare with the plain tape curve.
:::

::: aside
It remembers every field it ever crossed. It keeps only the last one.
:::

[[pagebreak]]

## The head out of line: Azimuth

The head that reads the linear track has a narrow gap that should stand exactly square across the tape. On a tape recorded by another deck it rarely does. Tilted, the gap meets one edge of the track a moment before the other, and the head hears the average of the sound over that moment. Bass does not notice. Treble whose waves are about as short as that moment cancels itself. **Azimuth** is that loss, on the VHS tape model.

### The figures it is built on

| Figure | Value | Where it is from |
|---|---|---|
| The loss | 20 log of the size of sin x / x, with x = π f W tan(a) / v: 3 dB down at 0.443 of the first notch, notches at every multiple of it, faint lobes between | a 1967 tape recording handbook |
| Track width W | 1.0 mm, the mono linear track | an excerpt of the VHS standard, quoted elsewhere |
| Tape speed v | 33.35 mm/s in SP, a third of it in EP | as for Type = VHS |
| A well-set deck | 0' to 3' off | worked out from the service procedure (peaking an alignment tape) |
| A tape from another deck | 3' to 8' off | worked out from the tolerances; the spread is an estimate |
| The tilt wandering as the tape plays | about 2' peak to peak on a good professional machine; a slow wander from the tape's slitting, 0.3 to 0.9 m of tape long | measurements of professional tape machines, borrowed |

### What happens to the sound

1. **The tape.** Steps 1 to 3 of Type = VHS: the record level, the lift, the tape's curve.
2. **The tilted head.** The sound is averaged over the time the tilt takes to cross the track: W tan(a) / v. At 7.5' in SP that is 65 microseconds.
3. **The playback side.** Steps 4 to 7 of Type = VHS, and, much later, the B-Type NR decoder, which sees the dulled highs.
4. **The wander.** The tilt moves by up to 1' for the knob's position plus a tenth of the tilt (2' either way at 50 %): seven parts a slow drift, 0.03 to 0.3 Hz in SP and slower in EP, three parts a faster one, 1 to 3 Hz. That is the swish.

### What comes out, measured

| Test | Result |
|---|---|
| First notch and 3 dB point against the formula, 3.75' to 60', SP, LP and EP | within 0.5 % while the notch lies below about 8.8 kHz; within 2.5 % up to about 17.6 kHz |
| The response against the formula, down to -20 dB, below 20 kHz | within 0.6 dB |
| The first lobe past the notch (30', SP) | -13.3 dB, as the formula has it |
| 10 kHz at SP, 5', over a minute | 2.9 dB down on average, swinging between 2.1 and 4.0 dB down |
| 10 kHz at -30 dB, SP, 5', B-Type NR off / on | 2.9 dB down / 4.1 dB down |
| At 0' | the stage is not there; outside Type = VHS, Azimuth at 60' changes nothing, bit for bit |

### What is estimated

No VHS deck's tolerance for this tilt was found, and no measurement of one tape played on many decks. The ranges for a well-set deck and for a tape from another deck are worked out from the service procedure and from tape-standard tolerances; 60' at the top of the knob is a choice, a head knocked far out of line. The wander borrows from professional machines and audio cassettes, and its two speeds and their shares are estimates.

::: note Hear it
Load **VHS - Borrowed Tape** and play something with cymbals, then turn ^AZIMUTH^ back to 0' and up again: the shimmer dulls and starts to swish. Load **VHS - Wrong Deck EP** for the same at EP, where the first notch falls inside the band. Switch B-Type NR to ^ON^ and the top sinks further.
:::

::: aside
Two machines that never agreed on where up was.
:::

[[pagebreak]]

## The FM track: Type = Hi-Fi

A VHS deck marked Hi-Fi writes its sound a second way: as FM, laid deep into the tape by the spinning video heads, under the picture. It is far quieter than the linear track, and it fails in its own ways. **Type = Hi-Fi** is a real Hi-Fi deck's machinery, driven far out of spec, with the click amount given its own knob. At the bottom of every knob it is a deck in good order; the rest of each knob goes well past what a working deck does, because a deck in order is too clean to hear.

### The figures it is built on

The VHS Hi-Fi standard itself could not be read. Its values come through the datasheets of the chips that did the work inside the decks.

| Figure | Value | Where it is from |
|---|---|---|
| Reference level | 50 kHz of FM deviation at 1 kHz, taken here as a tone peaking at -8 dBFS | the chips' datasheets |
| Compander | 2:1 on record, 1:2 on playback, unity at reference level | the chips' datasheets |
| Its timing | 5 ms attack, 70 ms recovery (one chip: 4 and 65 ms) | the chips' datasheets |
| Its detector | a peak detector, the signal weighted toward the highs (240 and 24 microseconds) | one chip's datasheet and a secondary source |
| The emphasis | a noise-reduction lift (240 and 56 microseconds) and an FM lift (56 and 20 microseconds) | secondary sources, checked against the chips' figures at 10 kHz: +3.9 dB recording, -7.7 dB playback |
| The ceiling | 150 kHz of deviation, 9.5 dB over reference | the chips' datasheets |
| Channel noise | 55 dB under reference at full signal, rising 6 dB per octave; 1 dB more for every dB of signal lost | the 55 dB chosen inside the 54 to 60 dB measured on a bench; the rest is FM theory |
| Clicks | (B / 2√3) erfc(√CNR) a second, over a band B of 300 kHz | worked out from S. O. Rice's 1948 paper on FM noise; the band from a 1983 paper on VHS Hi-Fi |
| Head switch | 59.94 times a second, hidden by a 6 microsecond hold; what is left: 73 to 76 dB under a 10 kHz tone | the chips' datasheets |
| A weak signal | the sound held below -21 dB; the linear track after 0.3 ms below -17 dB; back after 7 to 8 turns of the head drum (233 to 267 ms) | the chips' datasheets |
| One head weaker | 3 to 5 dB is within service tolerance | a deck's service manual |
| Playback tolerances | level within 1 to 2 dB; the expander's slope 1.93 to 2.07 | deck documentation; the chips' datasheets |
| Two decks' detectors | times up to 20 % apart; peak or average detectors both in use | secondary sources |
| Dropouts | counted from 20 dB deep on the picture and from 15 microseconds; 1 to 10 a minute on a good tape, 80 on a poor one after 100 plays; the FM sound loses about half the picture's dB | tape patents; the share worked out from a recording formula |

### What happens to the sound, step by step

1. **Record level.** ^REC LEVEL^ makes the sound louder or quieter going in.
2. **The record side.** A lift of the highs, then the 2:1 compressor, which halves every distance in dB from the reference level: a sound 40 dB under reference goes onto the tape 20 dB under. Then the FM lift of the highs.
3. **The ceiling.** Past 9.5 dB over reference the FM deviation is cut off, hard. Through the compressor and the lifts, a steady 1 kHz tone reaches it 19 dB over reference, a 10 kHz tone 11.5 dB over. Because the compressor turns its gain up during a silence and needs 5 ms to bring it down, the first moments of a drum hit after silence reach the ceiling even with Rec Level low.
4. **The channel.** What the FM receiver gives back: the sound, plus noise (^HISS^), plus clicks when the signal is weak (^CRACKLE^: each one the receiver slipping a whole cycle), plus, 59.94 times a second, the handover from one head to the other (^HEAD BUZZ^). The noise and the clicks follow the signal's strength: ^CARRIER^, a small wander of its own (1 dB, never more than 3.5), ^DRIFT^, ^TRACKING^'s dips and weaker head, and ^DROPOUTS^.
5. **The playback side.** The FM lift taken off, the ^CAL^ error, the 1:2 expander, the noise lift taken off, and the level brought back down by what step 1 added. The expander doubles every dB again, so it pushes the noise down in quiet passages and lets it up under loud ones: the hiss moves with the music without Breathing. A wrong Cal comes out doubled, and with the expander's slope off it grows with the level, so the sound pumps.
6. **A weak signal.** Below -21 dB the deck holds the sound, which fades toward silence. Below -17 dB for 0.3 ms it crossfades, in 3 ms, to the linear track: the VHS tape model of the same input, in mono, at SP, 3 dB quieter, with its own hiss at twice the other Types' level. It comes back 7 to 8 drum turns after the signal does.

With every knob at rest the whole path is transparent, apart from the ceiling and a residue of the head switch 74 dB down.

### Each knob, from a deck in order to far past it

| Knob | A deck in order | At the top, past it |
|---|---|---|
| ^REC LEVEL^ | 0 dB at 56 % | +28 dB: well past the +16 dB the chips are tested to |
| ^CARRIER^ | 0 dB | -20 dB; the scale of the knob is an estimate |
| ^CAL^ | right | ±3 dB, with the expander's slope 2 ± 0.25: past real tolerances |
| ^HISS^ | 9 % at Master 0.0 dB: 55 dB under reference | 30 dB more than that scale |
| ^CRACKLE^ | the first 7 %: no clicks, the margin a 1983 measurement implies | 150 clicks a second on each channel |
| ^HEAD BUZZ^ | 0 %: hidden as the datasheets say | 20 dB past the largest spike a head switch can make |
| ^BREATHING^ | 0 %: two matched decks | another deck: times 20 % off and an average detector |
| ^TRACKING^ | 0 % | 4 dips a second, 14 to 30 dB deep; one head 4 dB weaker |
| ^DRIFT^ | 0 % | a slow wander 22 dB deep |
| ^DROPOUTS^ | 6 to 18 %: a good tape's 1 to 10 a minute | 300 a minute, up to 80 ms long |

### What comes out, measured

| Test | Result |
|---|---|
| Every knob at rest, 20 Hz to 20 kHz, -60 to +10 dB | within 0.001 dB of the input, apart from the two settings that reach the ceiling |
| The compressor, -60 to +16 dB | 2:1 within 0.004 dB; the expander undoes it |
| Its detector | attack 5.0 ms, recovery 70.0 ms |
| 10 kHz at reference, against 1 kHz | recording +3.8 dB, playback -7.7 dB (datasheet: +3.9 and -7.7) |
| Where a steady tone starts to clip | 1 kHz at +19.1 dB, 10 kHz at +11.4 dB over reference |
| Channel noise | 55.0 dB under reference at full signal, 50.0 at -5 dB, 45.0 at -10 dB; 6 dB per octave |
| Clicks a second on each channel, Crackle 10 / 25 / 50 / 75 / 100 % | 0 / 1.3 / 4.9 / 31 / 145, the same at Carrier 0 and -12 dB |
| Clicks in a dip, against Rice's formula | 3493 counted, 3495 expected; 24838 counted, 24820 expected |
| Head switch, 10 kHz tone, what is left below 3 kHz | -75.1 dB at Head Buzz 0 %; -46 dB at 100 % |
| The fall to the linear track | 0.3 ms after the signal drops below -17 dB; back 235 to 260 ms after it returns |
| Cal at the top / the bottom | a tone at reference +6.75 / -5.25 dB, one 40 dB under it +1.75 / -0.25 dB |
| Breathing 100 % | steady tones within 0.01 dB; bursts up to 4.5 dB off |
| Silence on the linear track, Hiss 50 % | -32.5 dBFS, against -69.4 on the Hi-Fi track and -38.5 on Simple |
| The most clicks before the deck falls back | about 970 a second on each channel |

### What is estimated

- **Deliberately past a real deck:** the top halves of Rec Level, Hiss (30 dB), Head Buzz (20 dB), Cal (its level and its slope), Crackle, Tracking, Drift and Dropouts. They are there to be heard; the bottom of each knob is the deck in order.
- **Estimates:** that the ceiling cuts hard; the compander's range (30 dB either way); that the noise stops rising 10 dB under reference however weak the signal; the scale of the Carrier knob; the click margin past the first 7 % of Crackle; the signal's own small wander; the point (5 dB of carrier to noise) where the deck gives up on clicks and falls back; where the hold sits and how it fades; the 3 ms crossfade; how often, how deep and how long Tracking's dips, Drift and Dropouts are past the counted figures above.
- **Worked out rather than read:** the click rate (from Rice's formula), the size of a click, the shape of what the head switch leaves.
- **Left out:** the extra clicks of loud passages (not confirmed), a difference between the left and right channels' signals, the tape speed (one deck measured EP 4 dB noisier, which Carrier covers), the level control some decks had on the Hi-Fi sound (the AGC knob is a different one).

::: note Hear it
Load **Hi-Fi - Clean Deck** and play something with quiet passages. Turn ^CARRIER^ down: the hiss comes up, and past about -14 dB the sound starts to drop to the dull linear track and back. Bring it back to 0 dB and turn ^CRACKLE^ up past half, then ^DRIFT^: the clicks come in bursts at the low points. Load **Hi-Fi - Wrong Deck** and set ^CAL^ back to right: the pumping stops.
:::

::: aside
Clean until the signal goes. Then somewhere else entirely.
:::

[[pagebreak]]

## The switch on the back: B-Type NR

The linear track hisses. When stereo came to VHS, that track was split in two, each half narrower and noisier, so those decks got the B-type noise reduction of the audio cassette. **B-Type NR** is that circuit.

### The idea

Hiss is a high sound, and you only hear it when the music is quiet. So the recorder lifts the quiet highs before they reach the tape, by up to 10 dB, and the player cuts them by the same amount afterward. The music comes back as it was. The hiss, which joined in between, has only been cut. Both sides leave loud highs alone: they cover the hiss by themselves, and lifting them would overload the tape.

### The circuit

The model is the application circuit of the Signetics NE545, a chip made for this job, with the part values printed in its datasheet:

| Part | Value | What it does |
|---|---|---|
| C301 | 5600 pF | with C302 and R301, the fixed half of the filter |
| C302 | 27 nF | |
| R301 | 3.3 kOhm | |
| R302 | 47 kOhm | with C303 and F, the sliding half |
| C303 | 4700 pF | |
| F | 700 kOhm at rest, down to 70 Ohm | a resistance the circuit itself controls |

The signal goes two ways. The main path passes it untouched. Beside it runs a side chain, a filter that lets only the highs through, and its output is added to the main path. That sum is the 10 dB lift.

The side chain also listens to itself. Its output is rectified into a control voltage, and that voltage turns F down. As F conducts, the filter's corner slides upwards, so less and less passes: the louder the highs, the less is added, until at the circuit's reference level nothing is. This is the sliding band.

The control voltage has two speeds. It follows the music with a time of about 100 ms, slow enough not to distort the sound. A sudden loud sound would get through boosted before that, so for a large jump the time drops to about 2 ms, and a clipper in the side chain, a pair of silicon diodes, holds the overshoot down for the instant in between.

The player is the same side chain turned around: connected in a loop, subtracting from the signal where the recorder added.

### Solved exactly

A loop of this kind is hard to compute, because the output depends on a filter whose setting depends on the output. The model solves the whole network for every sample, with its two capacitor charges and with F included, so nothing in the loop lags by a sample. As a result the playback side undoes the record side almost perfectly when nothing lies between them: on music, what remains is about 130 dB below the signal.

### Against the datasheets

The datasheets of the NE545 and of a second chip of the same kind, the TEA0665, give the record side's lift at eight points. Three things they do not give as numbers (one amplifier's gain, another's rise with frequency, and how F follows the control voltage) were fitted to those eight points.

| Tone | Level under reference | Datasheet | Model |
|---|---|---|---|
| 1.4 kHz | 20 dB | +4.4 dB | +4.3 dB |
| 1.4 kHz | 30 dB | +7.5 dB | +7.6 dB |
| 2 kHz | 25 dB | +7.0 dB | +7.2 dB |
| 5 kHz | 20 dB | +3.2 dB | +2.9 dB |
| 5 kHz | 30 dB | +8.2 dB | +7.9 dB |
| 5 kHz | 40 dB | +10.3 dB | +10.3 dB |
| 10 kHz | 20 dB | +2.6 dB | +2.9 dB |
| 10 kHz | 30 dB | +6.5 dB | +6.8 dB |

The chips themselves are specified to 2 dB.

Other things measured on the model:

- **Very quiet sound** is lifted 0.6 dB at 200 Hz, 3.7 dB at 600 Hz, 9.3 dB at 2.4 kHz and 10.3 dB at 5 kHz.
- **At reference level** the lift is under 0.2 dB.
- **Hiss** at 8 kHz, through the playback side alone, drops by 10.5 dB.
- **A sudden jump** from quiet to reference level overshoots by 0.9 dB and has settled within 5 ms. After the loud sound stops, the full lift is back in about 155 ms.

Two values are estimates: the level at which the fast smoothing takes over, and the shape of the diodes' curve. The model takes the circuit's reference level as -8 dBFS, the same level the VHS tape model takes as the deck's.

### The clipper: NR Clipper

The ^CLIPPER^ knob sets where the diodes start to conduct, on the record side and the playback side alike.

| Setting | Measured |
|---|---|
| 0 % | 1 kHz at the NR's reference level: under 0.001 % distortion. 10 kHz 10 dB over it: under 0.3 %, inside the chips' specification. A sudden jump is still caught. |
| 50 % | The amount of every version before 1.8, which used a hard clamp: the third harmonic of 1 kHz at reference level within 0.3 dB of it, its hold on a jump within 0.01 dB. The diodes' knee is round, so it starts lower down: a tone 10 dB under reference level has 3.1 % where the clamp had 1.1 %. |
| 100 % | The side chain driven 30 times harder into the diodes: a loud 1 kHz tone about 10 % distortion. Brighter and louder as well. |

The clipper sits in the side chain, so the circuit around it shapes what it does: you hear it where the side chain is busiest, on quiet highs and the moments around them.

### Why it mistracks

The playback side decides how much to cut from the level it sees. If the tape gives back less than was recorded, it sees a quieter sound than the recorder did, takes it for one that was lifted more, and cuts more. So it makes every loss of the tape larger.

| Between the two sides | Without NR | With NR on both sides |
|---|---|---|
| The tape plays 2 dB quiet (5 kHz, 30 dB under reference) | 2 dB down | 4.3 dB down |
| The tape has lost its highs from 4 kHz (8 kHz, 25 dB under reference) | 6.5 dB down | 12.2 dB down |

In the plugin everything from Drive to Dropouts lies between the two sides. So with NR on ^ON^, Hi Cut, Slew, the VIBE stage, Drift and Dropouts all become stronger in the highs, and unsteady, because the cut moves with the music. That is the sound of a worn tape in a deck with the switch on.

### What it means for the knobs

- **It works on quiet highs.** Sound near -8 dBFS and above passes almost untouched on both sides. To hear NR, play something with quiet passages, or turn the input down.
- **Hiss is only reduced if it is on the tape.** With the noise's Position on Post, the hiss joins between the two sides and ^ON^ or ^PLAY^ cuts it. With Position on Pre it goes in before the record side, is lifted and cut like the music, and comes out as loud as before.
- ^REC^ alone is the lift without the cut: bright, airy, a little squashed, because quiet highs come up and loud ones do not.
- ^PLAY^ alone is the cut without the lift: dull, and duller the quieter it gets.

::: note Hear it
Load **Wrong Switch**, a tape recorded with the switch on and played with it off, and compare it with NR on ^OFF^. Then load **Stereo Rental**, with NR on both sides of an aged tape, and switch NR between ^ON^ and ^OFF^ during a quiet passage: the top end ducks and comes back with the music.
:::

::: aside
Built to take something away. Set wrong, it adds.
:::

[[pagebreak]]

## Four microphones: Mic Model = Modeled

This section is about the Modeled set; the INPUT page lists the Simple curves. Each of the four types is built from published figures for one kind of microphone of the period. Where a figure was missing, the value is an estimate, and the text below says so.

### One level for all four

A microphone overloads and hisses at a sound pressure, and a plugin only has digital levels, so the stage has to decide how loud a digital level is in the air. It takes a sound peaking at -8 dBFS, the level the rest of the plugin treats as the recorder's reference, to be 104 dB SPL: a loud voice close to the microphone, or a band heard from the crowd. 94 dB SPL (1 pascal), the pressure microphones are specified at, then peaks at -18 dBFS.

**This mapping is an assumption.** No document can fix it for a plugin. It was chosen so that the electret's documented overload lies 6 dB above reference: music played in at reference level passes cleanly, and Mic Gain +6 dB reaches the overload. The same mapping serves all four types, and every type's response is 0 dB at 1 kHz. Mic Gain moves the sound along it, as a louder or a closer source would.

The Camcorder stands further off. The model puts its camera across the room, 16 dB further from the source than a close microphone (about six times the distance in free field), so it hears everything 16 dB quieter, before Mic Gain's own change.

Its level control works from 60.8 to 82.8 dB SPL at the microphone. With the distance, that is -35 to -13 dBFS peak coming in at Mic Gain 0. Here is what Mic Gain does to ordinary material: music at -18 dBFS rms, and a sine at that level.

- **-12 to -6 dB: inside the range.** Loud and quiet parts 15 dB apart come out 3 to 4 dB apart (3 dB at -12). In a 2 s gap the hiss rises to within 28 dB of the loud part.
- **0 dB: at the top of the range.** The sine sits 1.8 dB inside it, with 0.28 % distortion; a tone peaking at -12 dBFS sits 1.2 dB past it. The music's loud passages hold the level control at its lowest, so they keep their 15 dB over the quiet ones, with a little crunch: the peaks come out 0.5 dB lower against the rest. The hiss in the gap is 54 dB under, and comes up some seconds after the music stops (7 seconds after this music).
- **+6 to +12 dB: past the range.** Loud sounds crunch. The sine has 0.7 % distortion at +6 dB and 3.1 % at +12 dB; the music's peaks come out 4 to 9 dB lower against the rest, and at +12 the loud and quiet parts are 13 dB apart. The hiss in the gap is 64 dB under, and the gap stays quiet for about 22 seconds before it comes up.

Mic - Camcorder 89 (Mic Gain +2 dB) and Mic - Wedding Video (+1 dB) put that -12 dBFS tone 3 and 2 dB past the top of the range: squashed, with a little crunch (0.6 and 0.5 % distortion).

### The figures they are built on

| Figure | Value | Where it is from |
|---|---|---|
| Electret: the capsule and the gate of its transistor | a first-order low cut; 100 MOhm and 30 pF: 53 Hz | J. Kean, "Design and Performance of Electret Condenser Microphones", Radio World |
| Electret: overload | above 110 dB SPL; negative-going peaks clip first | the same article |
| Electret: the highs | flat to 5 kHz, +1 dB at 8 kHz, +1.5 to +3 dB at 13 to 17 kHz | ten Panasonic WM-61A capsules measured by J. Neal, read off his plot |
| Electret: self-noise | 26 dB SPL(A) | a figure quoted for the WM-61A |
| Electret: sensitivity | -35 dB re 1 V/Pa | WM-61A |
| Camcorder: the record chain | microphone, mic amp, a voltage-controlled amplifier, an ALC detector on the output feeding back to it | JVC GR-C1 (1984) service manual, audio block diagram |
| Camcorder: microphone input level | -66 dBs (0.39 mV) | Sony CCD-M8U service manual (1985) and CCD-TR4 instruction manual; the JVC GR-C1's manual says -68 dBs |
| Camcorder: mic amp band | 20 Hz -12.8, 50 Hz -3.1, 100 Hz -0.6, 200 Hz to 1 kHz 0, 2 kHz -0.2, 5 kHz -0.6, 10 kHz -1.7, 15 kHz -3.6, 20 kHz -4.9 dB | Sony DCR-TRV900E (1998), the microphone input measured by D. Vrančič |
| Camcorder: ALC curve | full gain up to the knee, then 0.75 dB more output for 14 dB more input (1 : 19) | the same camera and measurements |
| Camcorder: ALC range | 22 dB with the microphone | Sanyo VM-RZ1P training manual; the Sony CCD-M8U's service manual checks at least 20 dB |
| Camcorder: mic amp overload | 0.95 V out at 21.5 dB of gain; 1.4 V at 24.3 dB | ROHM BA7780KV and Sanyo LA7471M datasheets, camcorder microphone amplifiers |
| Dynamic: response at 0.6 m | 50 Hz -16, 100 Hz -8, 200 Hz -4, 500 Hz -1.5, 2 kHz +1, 4 kHz +4, 5 kHz +5, 6.5 kHz +2, 8 kHz +3, 10 kHz 0, 15 kHz -10 dB | Shure 515BSM user guide, figure 1 (the Unidyne B family of the 515SA and 515SB), read off the plot |
| Phone: sending response | 24 points from 100 Hz to 8 kHz | CCITT Recommendation P.48 (1988), Table 1: the intermediate reference system, "based on the mean characteristics of many commercial circuits" |
| Phone: carbon microphone | the second harmonic is the main distortion; sensitivity rises with sound pressure | patents on carbon transmitters; White and Louie, The Audio Dictionary |
| Phone: line noise | at most -65 dBm0p | CCITT G.712 |
| Boombox: record ALC | 45 dB of input, from -60 dBm, give 3 dB of output; a peak detector on the output | Sanyo LA3220 datasheet, a radio-cassette record amplifier |
| Boombox: distortion under ALC | 0.5 % typical, 2 % at most; 3 % at the end of the range | LA3220; ROHM BA3308 |
| Boombox: ALC recovery | set by 22 uF and 1 MOhm | ROHM BA3308 application circuit |
| Boombox: the cassette | 50 Hz to 10 kHz, S/N 45 dB | Sharp QT-27 radio cassette service manual |
| Boombox: the built-in microphone | mono | the same manual |

### Each one, step by step

**Camcorder**

A camcorder's built-in microphone was a decent electret. What gave its sound away was the record chain behind it: a mic amp, then a level control with a great deal of fixed gain in front of a short range. The model follows the JVC GR-C1's chain. It is mono: one built-in microphone, one audio track, so left and right are summed first.

1. **The distance.** The source is heard 16 dB quieter: a camera across the room.
2. **The capsule.** The electret's highs: one peak filter gives the WM-61A's rise, flat to 5 kHz, a little up at 8 kHz, about 2.5 dB up around 15 kHz. Its low cut: the capsule and the gate of its transistor form a first-order low cut at 53 Hz. Its self-noise: white noise at 26 dB SPL(A). Its overload: the transistor gives way gently above 110 dB SPL, the negative half of the wave first, reaching 1 % distortion there, second harmonic as well as third.
3. **The mic amp's band.** A second-order low cut and a first-order top cut, fitted to the TRV900's measured microphone input: 3 dB down at 50 Hz on top of the capsule's own cut, and a soft top, 1.7 dB down at 10 kHz and 3.6 dB at 15 kHz.
4. **The mic amp's overload.** Both halves alike, 1 % distortion at 107 dB SPL: the level at which the two datasheets' microphone amplifiers reach their maximum output with this capsule. It gives way before the capsule's transistor does.
5. **The ALC.** A fixed record gain of 42 dB. The camera's nominal microphone level, -66 dBs, serves as the knee: from this capsule that is 60.8 dB SPL at the microphone, -35 dBFS peak coming in at Mic Gain 0, and the gain brings it to 1.2 dB under reference. Above the knee a peak detector on the output turns the gain down by 18 dB for every dB it sees: 22 dB of input give 1.2 dB of output, so the end of the range, 82.8 dB SPL, comes out at reference. There the gain has come down by 20.8 dB, as far as it goes; past it the output follows the input up again.
6. **The gain element's distortion.** The Boombox's, after the ALC: 0.3 % at the end of the range, rising quickly past it.

The level control's timing is an estimate. No camcorder of the period has its ALC's time constants in a document that could be read: the JVC's are on its schematic, but not legibly.

- **Attack.** The detector charges with 20 ms, slower than the Boombox's, because a camcorder's level control is reported to let a sudden loud sound distort before it reacts.
- **Recovery.** It discharges with 19 seconds, which brings the gain back at 8.2 dB a second, the whole 20.8 dB in about 2.5 seconds. That is faster than the Boombox, because the Sanyo manual says the recovery is shortened for the microphone, and slow enough for the "several seconds" reviewers describe.
- **After a sound louder than the range,** the detector holds more than it needs and the gain stays at its lowest until that has drained away. At Mic Gain 0 the gain starts back 2 seconds after the -12 dBFS tone stops and 7 seconds after the music; at +12 dB, 22 to 24 seconds after.

There is no mechanism noise. A camcorder's microphone does pick up its own motors, the makers say so, but no level or spectrum was found for it. The only noise is the capsule's, and the ALC lifts it in every pause: 17 dB down right after a sound in its range, then up with the gain, to the full 42 dB of record gain.

**Dynamic**

Four filters fitted to the twelve read points: a gentle low cut, the presence peak, the smaller peak above the dip at 6.5 kHz, and the fall above 10 kHz. A moving coil does not overload at these levels and its own noise is far below a recorder's, so there is neither. There is no proximity lift: the guide gives it only at 1 cm, and no distance in between is documented.

**Phone**

1. **The carbon's sensitivity.** Below reference level a carbon microphone grows less sensitive the quieter the sound: here by a quarter of a dB for every dB, by 10 dB at most.
2. **Its distortion.** A second harmonic of 3 % at reference level.
3. **The reference telephone.** Eight filters fitted to all 24 points of the P.48 table: the steep low cut, the broad rise to 2.5 to 3 kHz, and the cliff above 3.4 kHz.
4. **The line.** Noise at -65 dBm0 in the band from 300 Hz to 3.4 kHz.

A phone line carries one channel, so the Phone sums left and right before step 1 and is mono.

**Boombox**

1. **The capsule.** The Camcorder's electret, its step 2 above, and only one: the built-in microphone of a radio cassette is mono, so the Boombox sums left and right first.
2. **The ALC.** A fixed record gain of 37 dB brings the bottom of the ALC's range (-60 dBm from the capsule, 66.8 dB SPL, -45 dBFS here) up to reference level. Above it, a peak detector on the output turns the gain down by 14 dB for every dB it sees above reference: 45 dB of input give 3 dB of output, to the end of the range 45 dB up. The detector charges within milliseconds and lets go through 22 uF and 1 MOhm: a time of 22 seconds, of which the loop needs only the first third, so the gain comes back at 5.5 dB a second.
3. **The gain element's distortion.** 0.5 % at the level of the LA3220's measurement, a little less at the start of the range.
4. **The tape.** Its hiss, 45 dB under the level the ALC records at, and its band, 50 Hz to 10 kHz.

### What comes out, measured

| Test | Result |
|---|---|
| Phone against the P.48 table, 100 Hz to 3.5 kHz | within 0.2 dB at all 20 points |
| Phone at 4 and 5 kHz | -33.6 and -49.1 dB (table: -33.5 and -48.5) |
| Phone at 6.3 and 8 kHz | -76 and -92 dB (table: -70 and -86): a little deeper |
| Phone, 1 kHz at reference level | second harmonic 4.7 % (3 % at the microphone, lifted 4 dB by the curve at 2 kHz) |
| Phone, 20 dB under reference | comes out 25 dB lower; never more than 10 dB under a plain microphone |
| Phone, silence | line noise -65.0 dBm0 |
| Dynamic against the Shure points | within 0.8 dB at all twelve, worst at 500 Hz |
| Camcorder, the capsule | 3.0 dB down at 53 Hz; +0.3 dB at 5 kHz, +0.7 dB at 8 kHz, +2.5 dB at 15 kHz |
| Camcorder, the mic amp against the TRV900 | within 0.2 dB at every point from 20 Hz to 20 kHz |
| Camcorder, the capsule's transistor at 110 dB SPL | 1.0 % distortion, the negative peak the lower |
| Camcorder, the mic amp at 107 dB SPL | 1.0 % distortion, both halves alike |
| Camcorder, 1 kHz from 20 dB under the knee to the end of the range | on the curve within 0.13 dB; above the knee 0.053 dB more output per dB of input (1 : 19) |
| Camcorder, the end of the range | out at reference (+0.1 dB), 0.3 % distortion |
| Camcorder, 9 dB past it | 8.3 dB more output, 2.3 % distortion |
| Camcorder, a sound 20 dB louder than the one before | 11.4 dB over at once, back within 1 dB after 8 ms |
| Camcorder, after a loud passage | the gain comes back at 8.23 dB a second (the 19 s detector gives 8.23); from 18.9 dB down it is within 1 dB of full gain 2.1 s later |
| Camcorder, silence | the capsule's hiss through the full record gain: -48 dB(A), 37 dB under a reference sine |
| Camcorder, silence right after a sound in its range | 17 dB lower, rising with the gain |
| Boombox, 1 kHz from -70 to -45 dBFS | 37.2 dB of gain, straight |
| Boombox, 1 kHz from -45 to 0 dBFS | out at -8.0 to -5.0 dBFS: 45 dB in, 3.05 dB out |
| Boombox, under ALC at -20 dBm | 0.9 % distortion, the capsule's share included |
| Boombox, a loud sound from rest | held within about 5 ms, after a short burst |
| Boombox, after a loud passage | the gain comes back at 5.53 dB a second (the 22 uF and 1 MOhm give 5.53) and is back in full 6.5 s later |
| Boombox, silence right after a sound | the tape's hiss, -56 dB(A) |
| Boombox, the same silence 11 s later | -51 dB(A): the capsule's hiss at full gain on top |

### What is estimated

- **The level mapping** above.
- **Camcorder and Boombox:** that "begins overloading" means 1 % distortion; that the positive half gives way 6 dB later than the negative (no figure was found); the middle of the spread of the ten measured capsules.
- **Camcorder:** its distance from the source (16 dB, a camera across the room: set by ear); the timing of its level control, both its attack (20 ms) and its recovery (19 s, 8.2 dB a second); that the camera's nominal microphone level is the ALC's knee; that the camera's capsule is as sensitive as the WM-61A (with a less sensitive one the knee moves up by as much); that the mic amp overloads on both halves alike; the distortion after the gain element, taken from the Boombox's radio-cassette IC; and that a 1980s camera's microphone input had the band measured on a 1998 one. The ALC's knee is hard; the TRV900's is soft, so just above the knee the model comes out up to 1.7 dB lower than that camera.
- **Phone:** both carbon effects are documented only in kind, so their amounts are estimates, kept modest: 3 % second harmonic, a quarter of a dB per dB down to 10 dB, following the level within 1 ms up and 50 ms down. For the line noise: the limit taken as the level, the reference junction taken as 0 dBr in 600 Ohm, the band edges as gentle ones, no psophometric weighting.
- **Boombox:** the ALC's attack (no charging current is published): 5 ms; that its range starts at the capsule level the WM-61A's sensitivity gives; that it starts where the output reaches -8 dBFS; the cassette's band edges taken as -3 dB points; its hiss measured in that band without weighting.
- **Left out, for want of figures:** a camcorder's wind filter, its motor noise, how a microphone's housing colors it, the proximity effect at ordinary distances, the carbon's own noise, and the 8-bit coding of digital phone lines.

::: note Hear it
Load **Mic - Bootleg Concert** and stop the music: within seconds the hiss and the room climb up as the ALC lets go, and the next note slams them down. Load **Mic - Answer Machine** and play a voice that goes from loud to soft: the soft words sink further than they should. In **Mic - Camcorder 89**, turn ^MIC GAIN^ up and listen to kicks and loud chords crunch; stop the music and, some seconds later, the hiss and the room come up behind the camera's level control. For the Dynamic, choose Init, switch the Mic on and pick it: a presence lift, nothing more.
:::

::: aside
The cheapest part in the machine, and the nearest to the sound.
:::

[[pagebreak]]

## The deck's level control: AGC Model = Modeled

In an early VHS deck an automatic gain control set the record level. **AGC Model = Modeled** is the record level circuit of one early VHS deck, rebuilt from its service manual: the schematic, the parts list and the description of the circuit. The AGC entry on the DECK page describes the Simple AGC.

### The circuit

The deck's audio chip has a gain element at its input and an output amplifier after it. The output does two jobs: it is the deck's audio out, and it feeds a detector that sets the gain. So the control is a loop: the detector hears the output, after the gain has already turned it down.

| Part | Value | What it does |
|---|---|---|
| C70 | 4.7 uF | couples the output into the detector |
| R103 | 1 kOhm | in series with C70 |
| R104 | 22 kOhm | to ground: the path that lets C70's charge drain |
| D21 | germanium diode | passes the positive half of the wave only |
| C80 | 47 uF | holds the rectified peak: its voltage sets the gain |
| R107 + R108 | 1.2 MOhm + 560 kOhm | drain C80 slowly; their junction carries the control voltage to the chip |
| C81 | 0.01 uF | at the control input: a lag of 3.8 ms |
| a switch | | shorts C80 in playback, so every recording starts at full gain |

The values come from the schematic, checked against the parts list.

### How it moves

**Down, in two steps.** When a loud sound arrives, C70 and C80 charge together through the diode. C70 is ten times smaller, so it fills ten times faster and then blocks: within a few cycles C80 has taken about 9 % of the excess. Because the gain law is steep, that alone is a cut of 10 dB or more, reached in about 11 ms. The rest follows as C70's charge drains through R104, over about half a second.

**Back up, slowly.** When the sound stops, the diode stops conducting, and C80 can only drain through R107 and R108. That takes over a minute to empty it, and the gain comes back at about 1 dB per second. Nothing holds the gain down on purpose; the slow drain does it.

### The gain law and the levels

The chip's own datasheet was not found. The replacement part's datasheet gives two points at 1 kHz: 0.55 V out for 0.25 mV in, and 0.8 V out for 25 mV in, "AGC 40 dB". That is 40 dB more input for 3.25 dB more output, about 12 : 1. It gives no curve and no timing.

So the model takes the simplest law that meets those points: above a knee, the gain falls in a straight line in dB as C80's voltage rises (as a transistor junction used as a variable resistance would make it), down to at most 40 dB. Two numbers of that law were fitted on the circuit itself, with a steady 1 kHz tone: where it starts (0.769 V on C80) and how steep it is (88.3 dB per volt).

The level comes from the service manual's adjustment: the reference input is set to give 2.2 V peak to peak at the output, 1.1 V peak. The plugin takes its reference level, a peak of -8 dBFS, to be that input.

Where the knee lies is not printed. The manual's adjustment procedure checks a tone 10 dB below the reference and expects it back near full level, which only works if the AGC is already at work there. So the model puts the knee 10 dB below the reference, peaks of about -18 dBFS.

### In the plugin

- **Stereo.** The deck was mono. The detector hears the louder of the two channels, and both get the same gain.
- **Unity at reference.** At the reference level the circuit cuts by 9.1 dB. The plugin lifts everything by that much, so a steady tone peaking at -8 dBFS passes at its own level, quieter sound comes up by 9.1 dB, and louder sound is cut.
- **The knob.** The detector always works on the circuit's full gain, so its timing never changes. The knob sets how much of its gain change you hear, in dB: at 50 % half of it, at 0 % none, and then the plugin skips the stage.
- **The start.** C80 is empty after a program change, as the deck's was at the start of each recording. For most of the first second, loud sound comes through lifted.

### What comes out, measured

A 1 kHz tone, AGC at 100 %.

| Test | Result |
|---|---|
| A steady tone at the knee, 10 dB under reference | no cut: lifted by 9.08 dB |
| At reference | cut by 9.08 dB: out at its own level |
| 10 dB over reference | cut by 18.23 dB (the circuit simulated alone: 18.2) |
| 30 dB over reference, 40 dB over the knee | cut by 36.75 dB: 3.25 dB louder out, as the datasheet gives |
| A jump of 20 dB from the knee | 10 dB of cut after 10.9 ms, 13.0 dB after 50 ms, 17.6 dB after half a second (of 18.2) |
| After that sound stops | the gain comes back at 0.98 dB per second; all of it in about 19 seconds |
| From rest, a tone at reference | within 1 dB of its level after 0.85 s |

### What is estimated

- **The gain law:** its shape. Only the two datasheet points are known; the straight line in dB is an assumption, and its steepness and starting point follow from it and from where the knee is put.
- **Where the knee lies:** 10 dB under the reference, read from the adjustment procedure. The evidence is not all one way, and anything from 20 dB under the reference to the reference itself is possible.
- **The diode:** as a germanium diode, 0.15 V and 100 Ohm; the resistance of the chip's output, 100 Ohm; that the output clips at 4.5 V either side (it decides only how hard a sudden loud sound charges the detector).
- **The control range:** 40 dB, the datasheet's test condition. The datasheet gives no maximum.
- **That the chip's gain follows its control input at once.** Only C81's lag is in the model.
- **Left out, for want of figures:** any leakage of the germanium diode and any current drawn by the chip's control input, which could only make the recovery faster (up to about 2.5 dB per second); any load on the audio output that would speed up the second step of the attack.

::: note Hear it
Choose **Init**, switch **Deck Power** on, set **AGC** to 100 % and **AGC Model** to Modeled. Play a drum loop with a quiet break: the AGC holds the hits down, and in the break the room and the hiss rise slowly, a dB a second, long after a Simple AGC would have come back. Then set AGC to 50 % for half of that.
:::

::: aside
It listened to itself. It took a long time to forget.
:::

::: chapter
id: switches
title: ＳＷＩＴＣＨＥＳ
jp: スイッチ
word: SWITCHES
toc: The master switches
epigraph: One click, and a small red light in the dark.
:::

Every section of the machine has its own switch, so you can take a part out without touching its knobs. These are all of them.

[[switches]]

**Animation**, **Visual Vibes**, **GPU Vibes**, **Vibe Look** and **HQ** are not part of the programs: choosing a program leaves them as you set them.

## What a switch leaves in

- **VIBE's power** off: Hi Cut stays in. With Type on Hi-Fi, the seven controls the Hi-Fi track had taken go back to their own stages, and B-Type NR works again.
- **WOBBLE's power** off: the two filters of the WOBBLE page stay in.
- **Noise** off: silences every noise, the Whistle, the head-switching buzz and the modeled microphones' own noise included. In Hi-Fi it also silences the FM channel's noise, clicks and head switch, and the linear track's hiss; the holds and the falls to the linear track stay, as they are part of the deck.
- **Deck Power** off: AGC, Drift, Tracking and Breathing stop, in every Type. B-Type NR, NR Clipper, HQ, Azimuth, Hysteresis, Animation, Visual Vibes, GPU Vibes and Dropouts keep working.
- **Animation** off: Visual Vibes shows nothing either, and GPU Vibes draws one still picture.

::: chapter
id: programs
title: ＴＡＰＥＳ　ＩＮ　ＴＨＥ　ＢＯＸ
jp: プログラム
word: TAPES
toc: All {{programs}} programs
epigraph: {{programs}} tapes in a box. The labels are handwritten.
:::

Choosing a program fades the sound out, starts the new tape and fades it in.

[[programs]]

## Five recipes

- **A deck with the bias set wrong:** set Type to VHS, switch ^HYSTERESIS^ on and turn ^BIAS^ down. Or start from **VHS - Bias Drift**.
- **A slow-speed (EP) tape:** set Hi Cut near 6 kHz, Lo Cut near 100 Hz and raise Hiss. Or set Type to VHS and turn TAPE SPEED to EP.
- **A standard-speed (SP) tape:** Hi Cut about 10 kHz, Lo Cut about 50 Hz. Or set Type to VHS with TAPE SPEED at SP.
- **A clean Hi-Fi sound:** start from **Hi-Fi - Clean Deck**. Or keep the wobbles and the noise low on any Type: the rotating heads have no wow or flutter to speak of.
- **A tape from another deck:** set Type to VHS and turn ^AZIMUTH^ to 3' to 8'.

::: chapter
id: notes
title: ＮＯＴＥＳ
jp: ノート
word: NOTES
toc: How it behaves, and what comes from real machines
epigraph: In pencil, on the inside of the sleeve.
:::

## How it behaves

- **Turning a wobble knob while sound plays.** A wobble depth or rate changes the plugin's own delay. The plugin follows a small move at a limited pace, so the pitch bends by a couple of percent at most. After a big jump, once the knob rests, the sound crossfades to the new delay in 25 ms (a brief blur) and the bend is over.
- **Timing.** The wobble delays hold the sound back by their resting length, a few milliseconds on most programs. HQ adds about 3 samples and Hysteresis about 1 ms. The plugin reports the total to the host as its latency, half a second after it stops changing, so a host that compensates keeps the track in time.
- **Skipped stages.** The plugin skips any stage whose amount is zero.

## What comes from real machines

| From VCR manuals and servicing books | In the plugin |
|---|---|
| The heads switch once per video field, 59.94 times a second, and the join is audible as a buzz on high notes. | Head Buzz |
| A Hi-Fi deck that loses its carrier makes static and falls back to the mono linear track. The right Hi-Fi channel fails before the left. | Tracking |
| Camcorder level controls duck fast, hold for seconds and creep back up. | AGC |
| Hi-Fi noise reduction breathes: 5 ms up, 70 ms back. | Breathing |
| A dropout is the tape lifting off the head, which costs the highs far more than the lows. | Dropouts |
| The line whistle of a TV set sits at 15.734 kHz. | Whistle |

This is what Head Buzz, Tracking, Breathing and the others do in Simple and VHS. No figures were found for their other times and depths, which are set by ear. The parts built from published figures are in the chapter ＩＮＳＩＤＥ　ＴＨＥ　ＭＡＣＨＩＮＥ.

::: chapter
id: compat
title: ＯＬＤ　ＴＡＰＥＳ
jp: 互換性
word: OLD TAPES
toc: Projects made with older versions
epigraph: Nothing you recorded is lost. It only waits.
:::

**Will your old project sound the same? Almost always, yes.** A project made with an older version loads with every setting in place, and one saved with 1.3 to 1.7 sounds as it did. Every new control starts where it changes nothing, and every older program is unchanged. The few exceptions are below.

## The exceptions

- **HQ with a modeled microphone or B-Type NR (projects from before 1.7).** HQ now also covers the modeled microphones and the record side of B-Type NR. The false tones they used to fold back into the midrange are gone; level and tone stay. The programs that use them stay within a third of a dB of 1.6 below 10 kHz. Nothing to do.
- **HQ on, with a clipper driven hard (projects from before 1.8).** With HQ on, Drive, the Simple saturator, the Hi-Fi limiter, the VHS tape curve, Slew, B-Type NR and the Phone microphone now smooth each step they take, and the filters around them are steeper. You get fewer fold-back tones and the same harmonics. Sound below the clipping is unchanged. Nothing to do.
- **Hi-Fi with HQ on (projects from 1.7).** The hiss is 1.3 to 2 dB quieter than it was, and Crackle and Head Buzz 0.5 to 1 dB quieter (up to 3 dB with Breathing up). All three are now as loud as with HQ off. Raise them a little if you miss it.
- **HQ on (projects from before 1.8).** The sound comes about 1.7 samples later than in 1.7. The plugin tells the host, so nothing to do.
- **Whistle above 60 % (projects from before 1.7).** It is louder now, by up to 15 dB at 100 %. Turn it down if it screams too much. Up to 60 % it is unchanged.
- **B-Type NR (projects from before 1.8).** Its side-chain clipper is now a diode curve, a soft knee where 1.7 had a hard clamp. The project loads with NR Clipper at 50 %, the old amount, and differs only slightly, about 35 dB below the sound. Nothing to do.
- **Type automation recorded in 1.5 or 1.6.** It stores only a knob position, and Type gained a third position in 1.7, so the old VHS position now reads as Hi-Fi. Set the automation to VHS again. The project's own Type setting stays as it was.

With HQ off, none of the HQ items apply. With NR off, the B-Type NR item does not apply.

## Where an older project starts

- **New controls** start where the plugin sounds as it did without them: Scrape and Whistle at 0 %, B-Type NR at Off, Type at Simple, Azimuth at 0', Visual Vibes, GPU Vibes and Hysteresis off, NR Clipper at 50 %.
- **Mic Model and AGC Model** open on Simple in a project saved before 1.6, the microphones and the AGC it was made with. A new instance starts both on Modeled.
- **HQ** keeps the project's setting. A project saved before HQ existed opens with it off. A new instance has it on.
- **NR Clipper** starts at 0 % in a new instance.

## The programs

Every older program sounds as it did and keeps its number: newer programs come after Init and after each other. No older program uses the newer controls. The five with the Mic on keep the Simple microphones, and every program with the AGC up, Home Recording included, keeps the Simple AGC.

## What arrived when

### 1.1

- The Wobble and Noise switches

### 1.2

- The deck: Power, AGC, Drift, Tracking, Breathing
- Mix
- Programs: Bad Tracking, Six Hour Tape, Wedding Video, Hi-Fi Master, Edge Damage, Bootleg Concert, Public Access

### 1.3

- Animation

### 1.4

- Scrape
- Whistle
- HQ
- Programs: Sticky Tape, Tube TV, Worn Heads, Dirty Heads

### 1.5

- B-Type NR
- Sat Type, with the VHS saturator
- Programs: Stereo Rental, Wrong Switch, SP Tape, EP Tape
- Five older programs again with the VHS saturator: VHS - 3rd Gen Copy, VHS - Training Video, VHS - Six Hour Tape, VHS - Sticky Tape, VHS - Dirty Heads

### 1.6

- Mic Model: the four Mic Types built from published figures (Modeled), beside the ones before (Simple)
- AGC Model: the record level control of an early VHS deck (Modeled), beside the AGC before (Simple)
- The five programs with the Mic on again, on the modeled microphones: Mic - Camcorder 89, Mic - Answer Machine, Mic - Wedding Video, Mic - Bootleg Concert, Mic - Tube TV

### 1.7

- Sat Type Hi-Fi: the FM track, taking over Hiss, Crackle, Head Buzz, Breathing, Tracking, Drift and Dropouts
- The first Sat Type choice, 2-Band, renamed Simple
- Azimuth
- Visual Vibes
- Tape Speed names five more formats' speeds
- Whistle louder above 60 %
- Blocks renamed: SATURATOR to VIBE, HI-FI TRACK to ALIGNMENT, TRACKING (WOBBLE page) to WARP, DECK to AGC
- The power switches of NOISE and WOBBLE first in their rows; Drift moved to ALIGNMENT
- Hi-Fi programs: Hi-Fi - Clean Deck, Hi-Fi - Hot Signal, Hi-Fi - Worn Rental, Hi-Fi - Tracking Lost, Hi-Fi - Wrong Deck
- Two VHS programs with Azimuth: VHS - Borrowed Tape, VHS - Wrong Deck EP

### 1.8

- Hysteresis: the VHS tape recorded through a Preisach model, with Bias as a real bias control
- NR Clipper: B-Type NR's side-chain clipper as a pair of diodes, with its own knob
- Drive, Lo Sat and Hi Sat (Simple), Comp and Master read in real units
- Every power switch dims the controls it turns off
- The DECK page's bottom row is now GLOBAL (Animation, Visual Vibes, HQ), LINEAR (Hysteresis) and NR (B-Type NR, Clipper); the blocks SCREEN and QUALITY are gone
- Six programs with Hysteresis: VHS - Factory Aligned, VHS - Bias Drift, VHS - Starved Bias, VHS - Whisper Gate, VHS - Hot And Starved, VHS - Six Hour Starved
- Two programs with NR Clipper: NR - Fuzz In The Gaps, NR - Blown Encoder

::: chapter
id: rewind
title: ＲＥＷＩＮＤ
jp: 巻き戻し
word: REWIND
toc: Credits and license
epigraph: The counter runs back to zero. The tape remembers anyway.
:::

## Credits

**VHS Vibes** {{version}}, by **{{vendor}}**.

Inspired by the idea of James Peck's "VHS Audio Degradation Suite" for Reaktor: the order of the stages and what each one is for. All code is original. VHS Vibes takes nothing from the Reaktor ensemble and uses no samples: it synthesizes every noise.

## License

VHS Vibes is released under the **MIT License**. Copyright (c) 2026 {{vendor}}. The full text is in the file `LICENSE` of the project.

Project: `{{url}}`

## Colophon

The captions and titles on the plugin's screen, and in this manual, are set in MS Gothic, Times New Roman and Brush Script MT; the running text is Roboto. A script draws the cassette, the suns and the grids.

::: aside
ｂｅ　ｋｉｎｄ　・　ｒｅｗｉｎｄ
:::
