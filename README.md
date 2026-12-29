# Frank × OP-1 Field

A drummer built from parts, for the OP-1 Field. Dig through 100 grooves, swap out his limbs, get him drunk and punch in fills and rolls.

![The creature mid-groove](pictures/playing.png)

Frank is a drum sequencer by Sample Found, made as a pack for [open-field](https://github.com/LaP0573/open-field), the unofficial add-on system for the OP-1 Field. [The manual](manual.md) says how to play it.

## Before you use it

- **It is a beta.** It has been played on one OP-1 Field, running OS 1.7.3 with open-field 0.58. It has not been tried on 1.7.3+1 or beside other packs.
- **Keep your Field off OS 1.7.6.** A Field that has once been on it can never take open-field.
- **It needs open-field,** which replaces the unit's firmware with a patched one. Read [open-field's notice](https://github.com/LaP0573/open-field/blob/main/NOTICE.md) first: that can brick a unit, and it is at your own risk.
- **The pack changes nothing in the firmware.** Frank keeps his settings with your tapes, through open-field.

Not made, endorsed or supported by teenage engineering. The names OP-1 Field and teenage engineering are used only to say what this is for. Nothing of theirs is in this repository.

## What is here

| | |
|---|---|
| `Frank.pack` | The pack |
| `manual.md`, `changes.json`, `picture.png` | What open-field's install page shows |
| `generate/` | The groove engine, and the test that holds it to the original |
| `pack/` | The pack's source, build and checks |
| `mockups/creature/` | The drawing the pack's artwork is made from |
| `tools/` | Sets up the compiler on Linux |

Frank's groove engine comes from Sample Found's [Found OS](https://github.com/samplefound/found-os), where it was called Generate. That name stays in parts of the source, and in the key your tapes keep his settings under. [BUILDING.md](BUILDING.md) says how to build the pack.

## License

GNU Affero General Public License, version 3 only ([LICENSE](LICENSE)), with an added permission so it can be shared for use with the Field's closed system ([LICENSE-EXCEPTION.md](LICENSE-EXCEPTION.md)). Copyright (C) 2026 Sample Found. What came from others is in [CREDITS.md](CREDITS.md). The beats you make with it are yours.
