# battclock.resource

AmigaOS 3.x battery-clock resource for Emu68 on PCs. It discovers the CMOS
real-time clock and HPET through `devicetree.resource` and implements the
standard ResetBattClock, ReadBattClock and WriteBattClock vectors. Emu68 loads
the resource from its extension ROM.

## Building

Use the `m68k-amigaos` cross-toolchain with the AmigaOS SDK, CMake, Git, sfdc and xxd.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PWD/install" \
    -DM68K_CPU=custom -DM68K_FPU=custom -DM68K_CRT=custom
cmake --build build --parallel
cmake --build build --target install
```

The build produces `build/battclock.resource` and its ROM embedding header,
`build/battclock.resource.h`.

## License

MPL-2.0. The device-tree address and HPET counter routines are adapted from
[timer.device](https://github.com/AmigaPorts/timer.device/tree/c782583ea72c49ef7b0cdcb16902a897895baee0).
