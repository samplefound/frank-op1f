# Building Frank

On 64-bit Linux, `tools/setup-linux.sh FOLDER` fetches and builds everything needed into a folder of its own: the Blackfin compiler, its simulator, open-field at the commit this was built against, and Found OS. It needs git, gcc, g++, make, bison, flex and the headers of gmp, mpfr and mpc. Then:

    generate/test.sh FOLDER/found-os
    pack/build.sh FOLDER/open-field
    pack/test.sh FOLDER/open-field FOLDER/toolchain FOLDER/simulator

- `generate/test.sh` holds the groove engine to the original's 65,060 test cases.
- `pack/build.sh` writes the pack into `build/`. The same source gives the same bytes as the pack in this repository.
- `pack/test.sh` plays the pack on the computer, compares 6,000 pictures, and runs the Blackfin code in the simulator.

None of these looks for a unit or writes to one.

## Where things are

- `generate/generate_int.h` is the engine in whole numbers. `gen_int_tables.h` is written by `make_tables.cpp`.
- `pack/art.h` is written by `make_art.mjs` from `mockups/creature/`. Change the drawing there.
- `pack/frank_card.s` is written by open-field's builder.
- Pack code has no floating point, no division by a variable, no memcpy or memset, and small stacks.
