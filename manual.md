# Frank × OP-1 Field

A drummer built from parts. Dig through 100 grooves, swap out his limbs, get him drunk and punch in fills and rolls.

Frank plays the drum kit you have loaded, in time with the tape.

![The creature mid-groove, with the four drums stitched along the bottom](pictures/playing.png)

> This is a beta. Update open-field on [the install page](https://lap0573.github.io/open-field/) first: Frank was made with release 0.58, and an older one may leave it out. If you haven't installed open-field yet, read the last chapter first: one wrong key in the install erases the Field.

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

He counts his two bars from where you press `play`, so start on a bar line.

To make a loop, switch the tape's loop off and record a little past the bars you want. Record onto an empty track, or a stretch of tape with nothing after it, because the extra bit records over whatever is there. Press `stop`, trim the end, then set the loop on the finished take. If you record past the end of a loop instead, the second pass lands over the first, and you can hear a flam where it comes around.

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

Keep key 1 down while you press an effect and the effect stays on. Press that effect again to end it, or tap key 1 alone to end them all. An effect key you were already holding when you pressed `play` has to be pressed again.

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

The groove, feel, takes, densities and mutes are kept with each tape. Open a tape that has never had Frank and it takes the settings you have now, even with the sequencer off.

## Good to know

- Frank plays while the drum is the instrument in hand. To play a synth over it, record the drums to tape first.
- `play` starts him at his top, wherever the tape is, so press it on a bar line. Come back from the synth, change kits or switch him on while the tape plays, and he comes in where he would have been by then. If he lands on another beat, as he can when the tempo was changed meanwhile, press `stop`, go back to a bar line and press `play`.
- Following another machine's clock hasn't been tried on a Field. He should play when the tape plays, as with the Field's own clock. A drum can ring on if that clock stops in the middle of a hit. Press `sequencer` to switch him off.
- The creature may move in small steps instead of smoothly. The notes keep their own time.
- Found a problem? Say what you pressed, which kit was loaded and which open-field release you have, at [the issues page](https://github.com/samplefound/frank-op1f/issues).

## If the Field won't start

Hold `help`, the speech bubble, as you switch it on, and keep holding until the start screen appears. It starts that one time without packs, so you can delete the pack's file from the `packs` folder in disk mode. On a Mac that takes an MTP program such as OpenMTP.

## Before you install open-field

This is for installing open-field, and for going back to the original firmware. [samplefound.com/frank](https://samplefound.com/frank#op-1) has the steps.

- **Check the OS version before anything else.** It shows as the Field starts, and has to be 1.7.3 or 1.7.3+1. If it shows anything else, don't update yet: read [open-field's guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first, because an update can bring 1.7.6. A Field that has once been on OS 1.7.6 can never take open-field.
- **Know what can go wrong.** open-field replaces the unit's firmware, which voids the warranty. A write that is interrupted or goes wrong can leave a Field unable to start for good, and bringing one back hasn't been tested.
- **Keep the copy of your own firmware.** The install saves it as `os-1.7.3-yours.ldr` in the folder you pick on the computer. Keep a second copy somewhere safe, because it is the way back to the original firmware. Skip teenage engineering's updates while you want to keep Frank, since any of them takes open-field off.
- **Copy your tapes and sounds to a computer first, and play the copies there.** A Mac needs an MTP program such as OpenMTP, and you quit it before the install. On the original firmware, a tape with capitals or more than 12 letters in its name can copy as an empty tape. Putting a whole tape back on a Field hasn't been tested.
- **One wrong key in the install erases the Field.** Holding `COM` while you switch on opens the bootloader menu. Press 3 there once and wait for the developer menu. In the developer menu, press 2 or 4, and only when open-field's steps ask for that key. Key 1 in the developer menu erases every recording and patch at once, without asking, and key 3 in it resets the calibration. Later in the install you switch the Field off and open these menus again the same way, with `COM` and then 3. Going back to the original firmware uses the same keys. Adding a pack or taking one off needs none of them.
