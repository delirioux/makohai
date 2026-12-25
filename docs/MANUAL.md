# Playing Makohai

## The screen

One screen, always the same: a mixing desk.

- The **header** names the group you are in (PLAY, SOUND, TRACKER, SONG, or EDIT and its lane), with four boxes for
  the bar in the phrase and the tempo.
- The **title** shows the setting in large letters, dots for where it sits in its group, and on the right what is
  about to happen (LAUNCH 3, DROP IN 2), the lane you act on when it is faded out or locked, or the queued style. Beside the group the header names the
  style playing.
  Messages appear here for a moment.
- The **lanes**: all six, always (LEAD, ARP, PAD, BASS, DRUMS, SFX, top to bottom). Notes scroll past the white "now" line; the past is dimmed. Solid blocks play
  now; outlined blocks show what the queued style will play. A faded-out lane is dark, a locked lane's name
  inverted. The white bar left of a name marks the lane the buttons and keys act on. (SONG's KEY row shows the chords
  here instead, its ARC row the arc, EDIT the step grid.)
- The **knobs**: KNOB 1 to 4, in the order they sit on the panel. In PLAY, SOUND and TRACKER they are four lanes side
  by side, each with its value for the setting in the title, as on a mixer: a window over the six lanes, in the
  screen's order. ALGORITHM moves the marked lane and the window follows it: LEAD ARP PAD BASS, then ARP PAD BASS
  DRUMS, then PAD BASS DRUMS SFX. The name over each knob says which lane it is. In SONG they are four settings of
  their own. A bar shows a share, a word under it what the
  value means. "-" means the setting does nothing on that lane.

## Knobs

| Knob | Does |
| --- | --- |
| SELECT | the tempo, everywhere |
| PRESETS | the setting: steps through the group's settings |
| ALGORITHM | the lane the buttons and keys act on (LEAD, ARP, PAD, BASS, DRUMS, SFX, in the screen's order) |
| KNOB 1 .. 4 | the setting for the four lanes in the window, as their names show (SONG: the four settings shown) |

Turning a lane's knob also makes it the lane the buttons act on. Hold **SEL** to turn in steps of 10.

## The settings

A group is a button; pressed again, it steps to its next setting, as PRESETS does.

| Group | Button | Settings (KNOB 1..4 = the four lanes in the window) |
| --- | --- | --- |
| PLAY | HOME | volume, style, sound, melody, rhythm, pitch, density, octave, change |
| SOUND | FX | reverb, filter, resonance, wobble, brightness, drive, crush, vary, mutate |
| TRACKER | ARP | pan, autopan, pan rate, swing, echo, slide, glides (the lead: how many of the style's own glides it keeps), porta, vibrato, tremolo, tremor, gate, retrigger, rate |

| SONG (GLO) | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| LIVE | style: playing, the next one; stopped, every lane at once, and a new song (MELODY at random) | blend | energy | space (the room) |
| KEY | key | scale | chords | bars per chord |
| ARC | arc on / off | build | peak | auto drop |
| SETS | set 1..8 (its style, or EMPTY) | load: turn right, the set at once | store: turn right, what plays now into the set | clear: three clicks right |

| EDIT | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| NOTES | step in the bar (1..16) | bar (1 .. your last + 1) | the length a note goes in with | undo: turn, one step back |
| FX | step | bar | effect at the step: VOL, SLIDE, UP, DOWN, VIB, RETRIG, CUT, DELAY | its value, 0..15 |
| PART | pattern (yours or the style's) | after your last bar: LOOP, PROFILE or MY STYLE | fill (the style LFO fills from) | copy (the lane SEQ copies from) |
| BAR | repeat: the bar before copied here, on to the next | transpose: the bar by scale steps | shift: the bar round by 16ths | bars: right = an empty bar in here, left = this bar out |
| RANGE | from bar | to bar | paste: those bars here | clear: three clicks right, those bars cleared |

## Setup

Hold **HOME** for SETUP; HOME (or any group button, or EDIT) leaves it. Where the lanes are, SETUP shows what
Makohai is (its version) and the **CPU**: how much of its time the sound takes, as a share, read every half second
(as [Tuna](https://github.com/delirioux/tuna)'s MENU and [Sill](https://github.com/delirioux/sill)'s show it; under about 90 % it plays clean). PRESETS steps through its rows:

| SETUP | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| LOOK | palette: MAKOHAI (its colours), AMBER, GREEN, CYAN, RED, MONO | screen: 100, 75, 50 or 25 % | lights: the keys' and buttons' glow on or off | SCOPE (a picture) |
| MIDI | the lead's channel | the pad's | the bass's | the drums' (1..16 or OFF) |
| MIDI 2 | the arp's channel | LANES (a picture) | STEREO (a picture) | SPECTRUM (a picture) |
| SYNC | CLK OUT: MIDI clock and START / CONTINUE / STOP out, on or off | CLK IN: follow a MIDI clock (EXT and its tempo while one comes in) | NOTES IN: MIDI notes play the marked lane | CC OUT: the lanes' settings as controllers |
| BACK | a picture behind the whole screen: OFF or one of the thirteen below (it starts on CRYSTAL) | its brightness, 10..60 % (30) | CYCLE: the next picture every 4, 8 or 16 bars (8), or OFF | PREVIEW: the picture itself |
| RESET | defaults: five clicks to the right puts everything back as it comes (patterns cleared); SAVE keeps it | a picture (turn: the next) | a picture | a picture |
| SYSTEM | stack: free, of 23 K (the least it has had free since power-on) | the interrupts' stack: the same, of 7 K | RAM free | the pool free (the big buffers) |
| AUDIO | the audio interrupt's worst time, µs | its average over the last half second | the worst as a share of the 5805 µs it has | any knob here starts the worst again |
| VOICES | what sounds now, in units of the voice budget | the most so far (any knob but LIMIT starts it again) | LIMIT: the budget, 20..100 (80) | LOAD, as on AUDIO |
| MASTER | GLUE: a compressor over the whole mix, SOFT (the default), FULL or OFF; SAVE keeps it | the stereo picture | the spectrum | LOAD, as on AUDIO |

The pictures fill the knobs SETUP has no use for. **SCOPE** draws the output's wave, held still on a rising zero,
with the waves before it going back into the screen. **LANES** is a level per lane, as lit blocks. **STEREO** is a
goniometer: left against right, turned so that one sound in the middle stands upright and a wide one spreads out
(it follows AUTOPAN and PAN RATE); the corners light up when a side nears full. **SPECTRUM** is what sounds by pitch,
bass on the left, hats on the right, as a landscape rolling away. RESET's three knobs each pick a picture:
**CRYSTAL** (a see-through faceted body turning, swelling on the drums), **TUNNEL** (flying down a tunnel at the
tempo), **DOTS** (a ball of dots that becomes a ring and back), **PLASMA**, **TWIRL** (a checker turning and
zooming), **STARS**, **FIRE**, **LOGO** (the logo with raster bars behind it), **SCOPE**, **SPECTRUM**, **MORPH** (a
wireframe that turns and wanders over the screen, melting from a cube into a star, an octahedron, a twisted cube, a
ball and a pyramid), **BOBS** (shadebobs: glowing blobs that add up where they cross, in bands of colour) and
**STATUE** (a marble bust of a young Greek god before a slow copper sky, with 3D chrome text running round its
outline: MAKE FIRMWARE NOT WAR). Which pictures RESET
shows is saved with SAVE. **BACK** puts one of them behind the whole screen, on every page (PLAY, SOUND, TRACKER, SONG, EDIT, SETUP), dimmed
so everything stays clear; the lanes' bands glow over it. With CYCLE it moves on to the next picture every 4, 8 or 16
bars, on the bar line, with a cut (blinds, a raster wipe, a dissolve, an iris or a push). SAVE keeps BACK and CYCLE
with the look.

**The voice budget.** Every voice costs the audio its time: a plain FM voice 2 units, flute and chip 3, strings,
supersaw and the orchestra hit 4, brass, violins, cellos and CHAOS 5, a drum or a noise 2 or 3. All that sounds may
cost at most LIMIT; a new note past it stops the quietest voice that is fading out (an echo's tail, mostly), else
the oldest. The styles alone stay under 80; ECHO on many lanes would go past it, and past what the FM-1 can do in
time (a crack across the whole sound). If LOAD ever goes near 100 %, lower LIMIT; if notes seem to vanish and LOAD
stays well under, raise it. SAVE keeps LIMIT.

Under LIMIT sits a **load guard**, as in Tuna, Sill and [Daurade](https://github.com/delirioux/daurade): when the sound takes more than 85 % of its time
twice in a row (filters, drive and echo on many lanes can do that even within LIMIT), one voice goes at once, and
one more each 6 ms while it lasts: first the quietest one fading out, else the oldest held one, never the newest
note of the lead or the bass. SETUP shows how many it took beside the CPU; if that number grows, lower LIMIT.

SAVE keeps the setup with everything else. SYSTEM and AUDIO only show; they are how a firmware that runs short of
memory or time is caught before it crackles or crashes. In the browser, SYSTEM shows N/A (there is no FM-1 memory
there).

## Buttons

Every button does one thing, everywhere. ENV, LFO, REC, EDIT and the keys act on the marked lane.

| Button | Does |
| --- | --- |
| HOME, FX, ARP, GLO | the groups PLAY, SOUND, TRACKER, SONG; pressed again: the next setting. From EDIT: back. Hold HOME: SETUP. SEL + HOME: DEMO |
| EDIT | the lane's own part, step by step, bar by bar (again: back); PRESETS through its five pages. SEL + EDIT: clear this bar (the last bar goes) |
| PLAY | stopped: start from the top with an INTRO (SEL + PLAY: everything at once). Playing: the END (SEL + PLAY, or PLAY again during the END: stop now) |
| SEQ | LAUNCH: every unlocked lane moves to the queued style at once, at the style's tempo. SEL + SEQ: launch and keep your tempo. On EDIT: COPY the whole part of the lane set on EDIT 2 into this one |
| REC | while playing, the marked lane alone at once. Tap = INTER (it plays alone for two bars, then the others come back one by one); hold = DROP (alone while held, everything back the moment you let go, with a crash and an impact). On EDIT: RECORD on or off (what you play goes into your part); SEL + REC: GRAB (what the lane plays now goes into this bar) |
| ENV | fade the lane out over a bar; again: back in. SEL + ENV: LOCK (it keeps its style when you blend or launch). On EDIT: TIE |
| LFO | a new idea for the lane, at once (MELODY moves on). On EDIT: GENERATE this bar: with FILL on OWN a variation of the one there (SEL + LFO: a fresh one), with FILL on a style a fresh one in that style |
| OCT- / OCT+ | the keys' octave (it also follows the marked lane by itself); both together: back to 0. On EDIT: the octave you enter in |
| SAVE | keep everything (settings and your parts); while playing it waits until you stop. SEL + SAVE: the audio interrupt's time in the header (also SETUP, AUDIO) |

## Demo

**SEL + HOME** fills the screen with the pictures while the music plays on. Every 8 bars it cuts to another one on
the bar line, with a cut of its own each time: a flash, blinds, a raster wipe, a dissolve, an iris, a dip to black, or
the new picture pushing the old one out. A drop (yours with REC, or the arc's) cuts at once with a white flash.
**PRESETS** cuts to the next picture (or the one before), **ALGORITHM** sets how often it cuts: every 4, 8 or 16
bars, or not at all. A word in the corner says what came. HOME, FX, ARP, GLO and EDIT leave DEMO and take you back
where you were; PLAY, SEQ, REC, ENV, LFO, SAVE, SELECT (the tempo), the four knobs and the keys go on working as
always, unseen. The pictures that colour every pixel (TUNNEL, PLASMA, TWIRL, FIRE, LOGO) draw in blocks of 2 x 2,
as on the old 320 x 200 screens; the rest draw in single pixels. The sound always comes first: drawing never takes
time from it, at most the pictures move a little slower.

<p align="center"><img src="screens/demo.png" width="320" alt="DEMO: the logo full screen, raster bars behind it"></p>

Every button and key glows faintly; lit means: the group you are in, EDIT, playing, a break, a launch waiting, the
lane faded out, a save waiting, the keys' octave off 0.

## What the knobs do

- **The musical settings** (PLAY: MELODY, RHYTHM, PITCH, and CHANGE at the end): **MELODY** picks the idea: every position is its own melody, riff,
  voicing or drum pattern, and turning back brings one back. Without a saved set every power-on sets each lane's
  MELODY at random, so Makohai starts with a new song each time; after a SAVE it comes back as you saved it. **RHYTHM** goes from slow long notes to busy 16ths (on
  the other lanes: sparser or busier). **PITCH** goes from small steps to wide leaps and a higher register (the bass
  jumps octaves, the pad's chords open up, the drums bring in the timpani). **CHANGE** says how soon new material
  comes: FROZEN (the same 16 bars over and over), 64, 32 or 16 bars. Every change is heard at once, from the next
  16th: the rest of the bar is written again.
- **Long arcs.** The lead thinks in 16-bar sections of two 8-bar periods: the motif stated, answered upside down,
  sequenced a step up and closed open on the third or fifth; then stated again, driven to the period's highest
  notes and closed on the root. The second period climbs higher. Every second time round the progression comes as a
  B section (its pairs swapped), so 8 chords make a 16-chord form.

- **Energy** (SONG, LIVE) adds to or takes from every lane's density at once: one knob for a build or a breakdown.
- **Space** (SONG, LIVE) is the room, a stereo reverb, and how loud it is. **Reverb** (SOUND) is how much of each lane goes into it. It starts with the sfx all the way in (100), the pad much (60),
  the lead some (35), the drums a little (18) and the bass hardly (3). VOLUME starts at 80, the arp at 60, the lead at
  50, the sfx at 30.
- **The arc** is off until you turn it on (SONG, ARC, knob 1). On: it starts with a few drum hits and builds bass,
  pad and lead in as the energy rises, breaks, drops and builds again; the ARC row draws it. DROP works without it.
- **Blend** moves lanes to the queued style from the bottom up: drums, then bass, pad, lead (the word under it
  says how far).
- **Density:** 50 % is the part as written. Lower thins it; higher adds notes, hats, ghost snares and fills.
- **Sound** (PLAY): AUTO follows the style (with MUTATE on, the style picks one of its fitting sounds per song, see
  below); or one of 68 patches, or one of six drum kits (STANDARD, TRACKER, ELECTRO, DEEP, PUNCH, METAL: hard and
  short). The patches, in
  families:
  - the first twenty: FM BASS, SLAP, PIZZ, SUB, BRASS, STRINGS, BELL, ORGAN, FLUTE, CHIP, RAZOR, PULSE, PIANO,
    E.PIANO, CHAOS, VIOLINS, CELLOS, SUPERSAW, AH VOX, ORCH HIT;
  - basses: PC BASS, SAW BASS, PICKBASS, UPRIGHT, SQR BASS, RUBBER, WARMBASS;
  - leads: SAW LEAD, HARDSYNC, SQR LEAD, PC LEAD, PC LEAD2, WHISTLE, OBOE, CLARINET, TRUMPET, SAX, BAGPIPE, VOX LEAD;
  - struck and plucked: MARIMBA, VIBES, KALIMBA, MUSICBOX, HARPSI, CLAV, GUITAR, MUTE GTR, HARP, KOTO, STEELPAN,
    TUBULAR, GLOCK, TOYPIANO;
  - organs: DRAWBAR, PERC ORG, REED ORG;
  - pads (sections of three players): WARM PAD, GLASSPAD, VOX PAD, ENSEMBLE, SWEEP, SAW PAD, SYNBRASS;
  - chips: CHIP 25 and CHIP 12 (pulses of a quarter and an eighth), CHIP TRI (a 16-step triangle);
  - and HONKYTNK (a piano with two more a little out of tune: BOOGIE's) and SHAKU (a bamboo flute, breath first:
    ZEN's).

  All of them are FM: two operators, and each operator has a waveform. Besides the sine there are the PC sound card's
  (half sine, rectified, quarter pulses, alternating, camel), a square and a saw, and sixteen single cycles drawn at
  power-on, 8-bit and 256 points each as a tracker's samples: triangle, two pulses, organ, two vowels, reed, bright,
  hollow, glass, string, clav, bassy, nasal, hard sync and the stepped triangle. The PC patches sound like a 90s
  sound card; the drawn ones like a tracker's chip samples.

  The drum kits:  (STANDARD, TRACKER, ELECTRO, DEEP, PUNCH). AH VOX is a choir's "aah": two voices a little apart, a
  breath, through the vowel's formants, swelling in slowly; DRIFT's pad sings it. PUNCH is the sharp kit: the kick
  clicks, the snare keeps its crack, the hats are bright. SUPERSAW is not FM: seven saws detuned around the note, wide and bright,
  for big chords and leads. ORCH HIT is the orchestra hit: one key plays the note with its fifth, octave and tenth
  above, brassy, with a burst of noise on the attack, gone in half a second; for stabs on the lead or the pad. DEEP has a kick that drops to about 33 Hz and rings long, with a dry kit around it; RAVE
  plays on it, and the styles use the orchestra hit in their own places (below); SUPERSAW is RAVE's arp. (A small speaker hardly plays DEEP's kick: use headphones or the output.) A kit has nine hits: kick, snare, hat, kettle drum, crash, clap (three quick bursts and a
  tail), open hat (the closed hat cuts it off), tom (toms in a row step down, as in a fill) and rim shot. RAZOR is a cutting, saw-like lead; PULSE a hollow one; PIANO and E.PIANO ring out. CHAOS is
  three sounds in one: a light saw lead, a heavy pad under it (two detuned oscillators, one an octave down, fading
  in slowly and out late) and brown noise that breathes with the pad. STRINGS, VIOLINS, CELLOS, BRASS and FLUTE carry
  a little noise in the tone (bow, breath), as recorded ones do; the kits' snares and cymbals ring darker and longer.
- **Vary:** each 4-bar phrase gives the lane a character on top of your effects: CLEAN, ECHO, SLIDE, BITE
  (brightness and drive), FILTER (a low-pass with resonance) or STUTTER (retrigger). VARY sets how far it reaches;
  the value shows the phrase's character. The lead starts at 40 %, the other lanes at 0. Your own settings stay as
  you set them; the lane on screen shows what plays.
- **Mutate:** every song plays the lane's sound its own way. From the song (the lane's MELODY) and the patch, the
  FM brightness, the modulator's ratio and waveform, a drawn waveform for another of its kind (kept as loud), and the
  attack, decay and release move; and with SOUND on AUTO the style picks the lane's sound from four that fit it (its
  own in half the songs; SYMPHONY's lead stays CHAOS). The same song always sounds the same; a new song (STYLE while
  stopped) sounds new. MUTATE sets how far (it starts at 40 %, the sfx has none); at 0 every patch plays as designed
  and every style its own sounds.
- **The tracker's effects** (TRACKER), per lane, as the effect column has them:
  - **PORTA** (1xx / 2xx): every note keeps rising (right) or falling (left) while it sounds, up to an octave a second.
  - **VIBRATO** (4xy): the pitch wobbles from the start of each note, up to half a semitone, 5.6 times a second.
  - **TREMOLO** (7xy): the volume wobbles, a cycle every 8th note, in time with the beat.
  - **TREMOR** (Ixy): the sound chopped on and off in 8ths, 16ths or 32nds: the trance gate.
  - **GATE** (ECx): notes cut short, at 100 % to 15 % of their length: staccato.
  - **SWING** (EDx): the off 16ths come later, at 100 % by a third of a step (triplet feel); a lane each, so the hats
    can swing while the bass stays straight.
  - **PAN** (8xx): the lane from left to right, with equal power: a lane sounds as loud wherever you put it, and in
    the middle exactly as before. The pad's and the sfx's voices keep their spread around it, the hats stay right
    of the drums. Every lane starts in the middle (PAN 0); the lead and the arp start with AUTOPAN at 20.
  - **AUTOPAN**: how far the lane moves away from PAN, to either side (100: from hard left to hard right, around
    the middle). How it moves is PAN RATE.
  - **PAN RATE**: NOTE puts each new note on the other side, left, right, left: a chord moves as one, and so do
    the hits that fall together on the drums; the echo and the retriggers bounce too. 8 BARS, 4 BARS, 2 BARS, 1/1,
    1/2, 1/4 and 1/8 sweep the lane slowly from side to side instead, a cycle that long, in time with the beat.
    Either way the sound glides across, so nothing clicks.
  Porta, vibrato and gate act on notes, so the drums and the sfx show "--" for them.
- **Filter:** one knob, left = low-pass, right = high-pass, centre = off. **Wobble** moves the cutoff in time with the
  tempo (1/1 to 1/16). On screen the filter darkens what it cuts away.
- **Brightness** raises the FM modulation: from a soft sine toward a buzzy saw. **Drive** saturates.
- **Slide** glides each note in from the last one. **Retrigger** makes a share of the notes stutter (always the same
  notes, so it stays a pattern); the rate sets 1 to 3 repeats per 16th. **Crush** lowers the bits and the sample rate.
  **Echo** plays two quieter copies a dotted 8th apart.
- **Stereo:** as a tracker spreads its channels left and right, Makohai spreads its voices: the pad's and the sfx's
  every other voice to the right, hats and crash right of centre, the lead and the arp moving a little from note
  to note (AUTOPAN), bass and kick in the middle. STRINGS and BRASS play as sections (two more players a little out of tune) and the strings swell in.
  HYPERSPACE's pad is chopped: the chord struck every 16th with an accent pattern, as a tracker re-strikes a long
  pad sample.
- **The form.** A piece has an INTRO, INTERs and an END, played by hand:
  - **INTRO** (PLAY): pad, drums or bass starts alone, chosen at random; the other two follow two bars apart, then
    the lead with the arp, and the sfx. All in after six bars. While Makohai is stopped the lanes already show the INTRO that
    PLAY will start; each stop picks a new one.
  - **INTER** (a tap on REC): the marked lane alone for two bars, then the others back one by one, a bar apart, in a
    random order.
  - **DROP** (holding REC): the marked lane alone for as long as you hold; everything back at once when you let go.
  - **END** (PLAY while playing): lead (with the arp), sfx and pad fade out one by one, a bar apart, then bass or drums; the one
    left (chosen at random) plays alone two bars and fades last. Then Makohai stops. The title says INTRO, INTER or
    END while one is running.
- **The eighteen styles.** Each is a chord progression, a part for each lane, an instrument for each, a tempo, and a way
  of playing. Change the mood with STYLE (SONG, LIVE) and SEQ. Without a saved set Makohai starts with OLDSKOOL.

| Style | Tempo | What it is |
| --- | --- | --- |
| EPIC | 125 | orchestral minor: long lead lines over strings, a driving bass, timpani, a tom fill every other phrase |
| HYPERSPACE | 130 | techno minor: power chords, a chopped pad, chord stabs, straight drums, a clap every other bar |
| FUSION | 125 | melodic major with a chromatic turn: a riff through every chord, a pedal bass, lush chords, the hat opening into the one |
| OLDSKOOL | 125 | the 4-channel sound: chords with a chip arpeggio into each phrase, an octave bass, a busy lead with an echo |
| SYMPHONY | 110 | the orchestra: two bars a chord, swelling strings, a lead on CHAOS, cellos, timpani |
| TROPIC | 110 | sunny mixolydian: chords on the off-beat, a deep bass with rests, rim shots, congas, a flute |
| STEEL | 140 | heavy: power chords, a galloping bass, double kick, tom fills, a saw lead that glides |
| DRIFT | 96 | floating: sus chords resolving, two bars a chord, swells, a breathy lead with a long echo, no snare, a soft rim |
| FUNK | 112 | a major vamp with a diminished passing chord: slap bass, clav stabs, ghost notes, an open hat, a rim |
| RAVE | 138 | four on the floor, claps, open hats: an acid bass that slides, organ chords, brass stabs, gusts of noise |
| DUB | 105 | the one drop (kick and rim on the three), an organ skank off the beat, a round bass with rests, a melodica in a long echo, a siren into the phrase |
| TRIBAL | 125 | minor pentatonic over open fifths: big drums, toms, a shaker, a breathy flute, brass held for the climax |
| FABLE | 150 | a fairy tale in major: pizzicato chords, an oom-pah clarinet bass, a flute, the xylophone, a triangle |
| PC FM | 125 | the 90s PC sound card: thin two-operator lead and chords, a fat FM bass, a plain beat |
| BOOGIE | 125 | the shuffle: a walking bass, honky-tonk piano on the off-beats, a hard snare, a sax riff |
| ZEN | 60 | slow, a five-note scale over fifths: a bamboo flute that bends, a held drone, a choir, one big drum, water |
| FACTORY | 185 | industrial, half-time: phrygian power chords, metal clanks, a growling bass, distorted strings, machine noise |
| AMIGA | 135 | the Amiga demo track: a breakbeat with ghost snares, a saw lead that glides and sings, string stabs, an octave saw bass, a fast chip arpeggio, the channels hard left and right |

- **How a style plays.** As a tracker musician plays the notes by hand: some lead notes glide in from the last one
  (STEEL most, DRIFT and FUSION often), long chords swell in or fade out (DRIFT and SYMPHONY most), and the lead
  gets an echo, a quieter copy three 16ths later (DRIFT, OLDSKOOL, RAVE). The style's echo adds to the lane's ECHO.
- **The styles use the tracker's effects** too, mostly note by note in their own effect column, as the modules'
  composers did: on every drop, in every style, the orchestra hits (also on DROP by hand); EPIC's long lead notes sing with vibrato and an orchestra hit opens each phrase and lands the drop;
  HYPERSPACE cuts its stabs short and dives the bass into the phrase; FUSION slides some lead notes in and swings the
  drums a little; OLDSKOOL does the 4-channel tricks (vibrato and slides on the lead, volume slides on the arpeggio
  chords, a retriggered snare fill); SYMPHONY gives its strings vibrato and an orchestra hit at the climax (the drop,
  or every 16 bars with the arc off); TROPIC swings drums and arp and spreads lead and arp wide; STEEL dives the lead
  off the phrase's last note and chugs the bass; DRIFT gives the pad a slow tremolo and the lead vibrato, spread wide;
  FUNK swings the drums, plays the clav and bass short and slides the bass; RAVE chops the pad in 16ths (a trance
  gate), hits the orchestra on the drop (every 8 bars with the arc off), on the DEEP kit with a supersaw arp; DUB
  cuts the skank short and echoes it and the rim shots, and its melodica wavers; TRIBAL's flute sings and slides;
  FABLE keeps its pizzicato short and its flute staccato now and then; PC FM gives the long lead notes vibrato; BOOGIE
  slides the sax in and keeps the piano short; ZEN bends the flute into its notes; FACTORY drives lead, strings and
  arp, dives the lead off the phrase, chops the bass, rolls the snare and hits the orchestra every 8 bars; AMIGA
  gives the lead vibrato and slides and dives it off the phrase, keeps the stabs short, retriggers a snare fill and
  pans the four channels hard left and right as the Amiga did. All of
  it comes on top of your settings: your knobs show yours, the lanes play both.
- **SYMPHONY** is the orchestra: two bars a chord in minor with a major dominant before the
  return; strings in open voicing (root, fifth, tenth) with a suspension resolving on each new chord and the inner
  voice moving on the last bar; a legato line in long arcs, on CHAOS; cellos and basses holding the root and walking
  down into the next chord; timpani on the one with a roll into each phrase, a bass drum every other bar, a cymbal
  on the phrase and a cymbal swell (sfx) before it; a march snare when the energy is up.
- **A lane's style** (PLAY) sets that lane alone; the queued style (SONG, LIVE) is the one blend and launch move to.
  While Makohai is stopped there is nothing to blend into: SONG's STYLE then switches every lane (not the locked ones)
  at once, with the style's tempo.
- **The lead** follows the chords: every beat is a chord tone, the notes between lead into the next one by scale
  steps, and each 4-bar phrase states a motif, answers it, varies it and lands on the root or third. Density adds a
  16th into a beat, never a stray note.
- Every setting acts at once: the music changes from the next 16th (a note already sounding plays on). LAUNCH and
  DROP too. Only ENV takes a bar: it fades.

## ARP

The sixth lane plays arpeggios: the notes of the chord that is playing, one after another, so it always fits the
harmony and moves with every chord change. Each style brings its own: EPIC plucks up and down, HYPERSPACE a pulse
going up, FUSION bells in broken thirds, OLDSKOOL the chip arpeggio, SYMPHONY a harp-like pizzicato in 8ths, TROPIC
an Alberti figure on electric piano, STEEL a saw running down, DRIFT slow bells, FUNK a random electric piano, RAVE
a supersaw going up, DUB an electric piano up and down in 8ths, TRIBAL a marimba in broken thirds, FABLE the
xylophone up and down in 16ths, PC FM a thin FM pulse going up, BOOGIE an Alberti figure on piano, ZEN a slow koto
in broken thirds, FACTORY random 16ths on a hard-sync lead, AMIGA a chip pulse going up in 16ths.

Its settings are on the knobs as every lane's (ALGORITHM to ARP, and the window shows it). **MELODY** steps to the next pattern: UP, DOWN, UP-DOWN, ALBERTI (low, high, middle,
high), BROKEN (in thirds) and RANDOM. **RHYTHM** makes it faster or slower (16ths, 8ths, quarters), **PITCH** wider or
narrower (1 to 3 octaves), **DENSITY** leaves out off-beat notes or throws in octave jumps, **CHANGE** moves to a new
pattern every 16 bars. The pattern runs on across bar lines, so a chord change lands in the middle of a run, as an
arpeggiator does. Like every lane it can have a part of your own on EDIT, fade with ENV and take the sound of any
patch.

## SFX

The SFX lane plays noise, no notes. Its sounds: **WASH** (filtered white noise with a slow sweep), **RISER**
(noise opening up under a tone that climbs four octaves), **IMPACT** (a falling sub and a noise burst), **ZAP** (a
laser: a sine falling fast), **CRACKLE** (vinyl clicks and hiss, far in the background), **BITS** (1-bit periodic
noise, the metallic 8-bit kind, on the chord's root, as quiet), **SURF** (dark brown noise in waves, brighter on each crest) and **GALE** (white
noise through a narrow band that wanders, a wind in gusts).

On **AUTO** (the default) it follows the arc: a gale fills the bar before each drop, the impact lands on it, and in
between it plays what fits the style: washes and surf for FUSION and DRIFT, surf and washes for TROPIC, washes and a
gale for EPIC, a cymbal swell and a far wind for SYMPHONY, zaps, gusts and bits for HYPERSPACE, crackle and bits for
OLDSKOOL, crackle for FUNK and BOOGIE, impacts and a storm for STEEL, zaps and a gust into every phrase for RAVE, a
siren into the phrase for DUB, a river and wind for TRIBAL, sparkles for FABLE, a zap and bits for PC FM, water for
ZEN, machines (bits, a hammer, screams) for FACTORY, a zap into the phrase and bits for AMIGA, more as the
energy and the density rise. With the arc off: a gale every 8th bar, an impact after it. The RISER is never chosen
on AUTO; turn it on yourself.
Turn **SOUND** (PLAY, the SFX knob) to one of the eight to hear only that one, in its own pattern. SOUND and TRACKER
give it the effects of any lane (a filter sweep over a wash, echo on the zaps). On EDIT the first eight white keys (F3 .. F4)
switch WASH, RISER, IMPACT, ZAP, CRACKLE, BITS, SURF and GALE at the cursor.

## Keys

- The keys play the marked lane, live, from F3 to G5 shifted by OCT- / OCT+: a note
  sounds as long as you hold it, with the lane's sound. On DRUMS the first nine white keys (F3 .. G4) play kick,
  snare, hat, kettle drum, crash, clap, open hat, tom and rim shot; on SFX the first eight its sounds. While it plays, the keys light up the notes the marked lane plays, as they sound (a note above or below the keys'
  range lights in the octave that is there; each note goes dark just before its end, so a fast run blinks note by
  note; a tracker arpeggio shows the note it is on); on DRUMS and SFX the white key of each hit. **The keys follow the
  lane:** marking a lane moves the keys' octave (OCT- / OCT+) to where it plays most of its notes, and while it plays,
  when most of a bar's notes have left the keys' range, the octave follows them. What you play is then in the lane's
  own register too. Stopped,
  the keys of the tonic are lit. The keys you hold are always lit.
- On PAD a key is a chord in key: the triad on that note in the song's scale (in C major: C, Dm, Em, F, G, Am, ...);
  SEL + a key the sus4. Your pad parts and recordings play the same chords.
- They change no settings: the key of the music is SONG, KEY.
- On EDIT the white keys are scale steps counted from the chord root: C4 is the root, D4 the next step, and
  so on (OCT- / OCT+ shift by a scale octave). A note goes in at the cursor with the set length, and the cursor moves
  on. Black keys: a rest; SEL + a black key: tie. On the DRUMS lane the first nine white keys (F3 .. G4) switch
  kick, snare, hat, kettle drum, crash, clap, open hat, tom and rim shot at the cursor (the rows K S H T C X O M R);
  a black key moves the cursor on.

Your patterns follow the chords, as the generated parts do: they are written in scale steps, not fixed notes.

## Your own parts

Each lane can have a part of its own, as long as you write it: up to 512 bars. EDIT opens where the music is: with your
part playing, on the bar that plays now; while the lane plays the style, on your first bar, with bars 1 to 4 filled
with what the style plays from the bar playing on (only if your part is empty, or was filled this way and not touched
since), so you start from what you hear. It sounds once you change a step, all four bars. EDIT shows one bar at a time, with a
band over it: the page (NOTES, FX, PART, BAR, RANGE; PRESETS steps through them) and a map of your bars, the one you
are on white, the one playing marked cyan. BAR moves through your bars and one more, the new bar after the last (the
grid says NEW BAR). Writing there makes the part a bar longer; you cannot go further, so a part never has holes at
its end, and at 512 bars BAR says FULL and there is no new bar. SEL + EDIT clears the bar you are on (on the last bar
it goes, and the part is a bar shorter); RANGE, CLEAR from bar 1 to the last clears the whole part.

**Recording.** On EDIT, REC switches RECORD on (the band shows a red light). While Makohai plays, the keys then play
the lane as usual and what you play goes into your part at the bar playing, on the nearest 16th; a note you hold
gets its length when you let go. Past your last bar the part grows by the bar right after it (so recording from the
song's start writes bar after bar); further on it goes round your bars, so you can overdub a loop. What you record
is heard from the next bar on. REC again stops it; UNDO takes a whole recording back.

**The effect column** (page FX), as a tracker row has it: each step can carry one effect with a value 0..15.
**VOL** sets the note's volume (0 = a 16th, 15 = full), **SLIDE** glides into it from the note before, **UP** and
**DOWN** make it rise or fall while it sounds, **VIB** gives it vibrato, **RETRIG** repeats it every value/6 of a
step, **CUT** stops it after value/4 of a step, **DELAY** starts it value/16 of a step late. The grid shows the
effect's letter under its step. The effects work on drums and sfx as well (volume, retrigger, delay).

**The tools.** UNDO (NOTES) takes the last change back: a step, a fill, a paste, a recording. BAR: REPEAT copies the
bar before into this one and moves on, a bar a click; TRANSPOSE moves the bar's notes by scale steps; SHIFT turns it
round by 16ths; BARS puts an empty bar in here (right) or takes this one out (left). RANGE: FROM and TO pick bars,
PASTE copies them here (over what is there, the part growing if it has to), CLEAR empties them. LFO writes this bar
from a style (FILL) or varies it; SEL + REC grabs what the lane plays; COPY (SEQ) takes a whole part from another lane.

Your part plays from the song's first bar: bar 1 of yours with the song's bar 1, and so on. AFTER (PART) says what
comes after your last bar:

- **LOOP**: your part again from its bar 1.
- **PROFILE**: the lane's generated part.
- **MY STYLE**: new bars in your manner. Makohai counts what your bars do at each place in the 4-bar phrase: which
  16ths have notes (or which drums), which scale-step jumps you make, how high and low you go. Each new bar takes one
  of your bars at the same place in the phrase, keeps most of its rhythm (or draws it from your counts), keeps some
  of its notes and moves the rest by your kind of jumps; the last bar of each phrase closes on your note. Drums keep
  most of your hits there and add the ones you often play. The more bars you write, the more it sounds like you.

SAVE keeps all parts (in a part of the FM-1's flash Makohai has to itself: every write is checked against it, and the
whole 6 x 512 bars with their effects always fit). A save of long parts takes up to two seconds; it waits until you
stop, as always. Parts saved before the effect column came in are not read: enter them again.

## MIDI

USB-MIDI, both ways. All of it is set on SETUP: MIDI and MIDI 2 (the channels), SYNC (what goes in and out); SAVE
keeps it.

**Out.** Lead, pad and bass on channels 1 to 3, the arp on 4, the drums on channel 10 (kick 36, snare 38, hat 42,
kettle drum 47, crash 49, clap 39, open hat 46, toms 50 48 47 45 43 as they step down, rim shot 37); MIDI changes
the channels or turns a lane off. The notes carry the accents as velocity. They leave from the sound engine itself,
in time with the sound, not a screen frame later. With CC OUT on, each lane's settings go out on its channel as they
change:

| Makohai | MIDI |
| --- | --- |
| VOLUME, and every fade and mute | CC 7 (volume) |
| PAN; AUTOPAN (each note's side before the note, a sweep as it moves) | CC 10 (pan) |
| VIBRATO | CC 1 (modulation) |
| SLIDE | CC 65 (portamento on) and CC 5 (its time) |
| FILTER (the low-pass side) and RESO | CC 74 (cutoff) and CC 71 (resonance) |
| REVERB | CC 91 |
| TREMOLO and TREMOR | CC 11 (expression), as they move |
| PORTA and the slides UP and DOWN | pitch bend, a range of 12 semitones (set on each channel with RPN 0) |

The drums send volume, pan and reverb only; the sfx sends nothing. A lane faded out (ENV, END, VOLUME 0) is silent
everywhere: no notes, no MIDI, and no load on the sound engine. With CLK OUT on, START (from the top) or the song
position and CONTINUE go out on PLAY, the clock (24 a beat) while it plays, STOP when it stops; not while a clock
comes in.

**In.** START plays from the top, every lane at once; CONTINUE goes on from where it stopped, or from a song
position the sender gave; STOP stops. With CLK IN on, an incoming clock sets the tempo (the header shows it, SYNC
says EXT) and keeps the beat in step with the sender; the tempo knob and the styles' tempos wait until the clock
stops. With NOTES IN on, notes on any channel play the marked lane as its keys do, with their velocity: chords on the
pad, the drums by their GM notes (the ones above, 35..57), the sfx on the white keys from F3; on EDIT they enter
steps, or record with REC. They are not sent back out. The browser version takes all of this from Web MIDI.
