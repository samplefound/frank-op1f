# Frank × OP-1 Field

A drummer built from parts. Dig through 100 grooves, swap out his limbs, get him drunk and punch in fills and rolls.

Frank plays the drum kit you have loaded, in time with the tape.

![The creature mid-groove, with the four drums stitched along the bottom](pictures/playing.png)

> This is a beta. Update open-field on the install page first: Frank was made with release 0.58, and an older one may leave it out.

## Wake him up

1. Press `drum` and load a kit.
2. Hold `shift` and press `sequencer`. Turn `blue` to **frank**.
3. Press `sequencer` to switch it on.
4. Press `play`. The tape and the groove start together, and `stop` ends both.

While the tape is still, Frank is silent and the creature sleeps. That is how it should be.

![The creature asleep, waiting for the tape](pictures/asleep.png)

Switch the sequencer off and the keys play your kit again.

## Record him to tape

With a count-in, Frank waits it out and starts with the recording.

To make a loop, switch the tape's loop off and record a little past the bars you want. Press `stop`, trim the end, then set the loop on the finished take. If you record past the end of a loop instead, the second pass lands over the first, and you can hear a flam where it comes around.

## Swap out his limbs

- `blue`: kick, the boot
- `ochre`: snare, the arm
- `grey`: hats, the hat
- `orange`: ghost notes, the ghost on a string

Turn a knob for a new take of that drum alone: 20 besides the original. Each one sews on a different part.

Hold `shift` and turn for density, from sparsest to busiest. The seven cells beside each drum show it.

Press a knob to mute that drum. Press again to bring it back.

## Dig for a groove

The black keys, from the left:

| Black key | What it does |
|---|---|
| 1 to 5 | Feel: mechanical, rigid, loose, sloppy, drunk |
| 6 | Back 10 grooves |
| 7 | Back 1 |
| 8 | Jolt: a groove at random |
| 9 | Forward 1 |
| 10 | Forward 10 |

A new groove starts clean, with every drum on its original take, density as played and nothing muted. Feel stays where you left it.

## Punch in

Hold a white key for the effect, let go to end it. From the left:

| White key | What it does |
|---|---|
| 1 | Hold: see below |
| 2, 3, 4 | Roll, speed roll, kick roll |
| 5 | Flam |
| 6, 7, 8 | Fill, fill without the hats, fill the hats alone |
| 9 | Strip: every drum at its sparsest |
| 10 | Half-time |
| 11, 12 | Repeat a quarter note, repeat an eighth |
| 13 | Drop the kick |
| 14 | Cut everything |

Keep key 1 down while you press an effect and the effect stays on. Press that effect again to end it, or tap key 1 alone to end them all.

![A repeat, with the creature leaving after-images](pictures/repeat.png)

## Read the stitches

The four rows along the bottom are the two bars, one row a drum.

- **Cross**: a hit
- **Slash**: a soft hit
- **Ring**: an open hat

## Which kits fit

| Key | Frank plays |
|---|---|
| F | Kick |
| F# | Closed hat |
| G | Snare |
| G# | Open hat |
| A | Ghost kick |
| B | Ghost snare |

These are the first keys on the left. The unit's fieldkit, lofikit and dcpu_04 kits are laid out this way. On the realkit kits the ghost notes land on other drums, so mute `orange` if they sound wrong. The perc kits have no kick and snare in these places.

## What Frank remembers

The groove, feel, takes, densities and mutes are kept with each tape.

## Good to know

- Frank plays while the drum is the instrument in hand. To play a synth over it, record the drums to tape first.
- The creature may move in small steps instead of smoothly. The notes keep their own time.
- Found a problem? Say what you pressed, which kit was loaded and which open-field release you have, at [the issues page](https://github.com/samplefound/frank-op1f/issues).
