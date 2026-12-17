# Goethe

Goethe learns a audio effect from a dry/wet
pair of recordings and export it as a
[Faust](https://faust.grame.fr/) Dsp file.

## Build

Requires GCC, 'make' and pthreads. You need
Faust to use the exported model.

## Usage

1. Modify config.h. Copy inc/config.def.h to
    inc/config.h and configure goethe.

2. Prepare dry audio. Put recordings in directory
    as 'dry0.wav' ... 'dry<NSEG>.wav', then run:

    ```sh
    ./out/gen_dry -p dry
    ```

    This writes 'dry.wav' to the current directory.

3. Render wet audio. Process 'dry.wav' through
    the effect you want to model. It must be same
    length as 'dry.wav' and sample-aligned with it.

4. Train.

    ```sh
    ./out/goethe -d dry.wav -w wet.wav -o model.dsp [-s SEED]
    ```

5. Use the model. more on [https://faustdoc.grame.fr/manual/tools/]

## License

MIT. See [LICENSE](LICENSE)

'inc/dr_wav.h' is by David Reid and is available
under public domain or MIT-0.
