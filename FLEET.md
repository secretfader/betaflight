# Fleet Patches

Betaflight with the changes my own aircraft need, kept on top of a stable
release so the firmware I fly is reproducible.

The `fleet` branch is `2026.12.1` plus the patches below. `master` tracks
upstream and carries nothing of mine. To move to the next release, rebase
`fleet` onto the new tag and rebuild.

## What Is Patched

**A fourth MSP port.** `MAX_MSP_PORT_COUNT` goes from 3 to 4, with the
`msp_4_uart` and `msp_4_baud` settings and the static assert that guards
them. Three is not enough for a quad with USB, a digital air unit, a Remote
ID module and a camera bridge: USB takes one, the air unit takes a second
alongside `FUNCTION_VTX_MSP`, Remote ID takes the third.

The failure this fixes is silent. `isSerialConfigValid()` rejects the whole
serial configuration when one port too many asks for MSP, so the port reads
back correctly in the CLI and is simply gone after a `save`, with nothing
printed. It looks like a save bug or a bad solder joint.

Offered upstream as betaflight/betaflight#16191.

## Building

A local `make` builds far less than the cloud build does. GPS and the
magnetometer are not included by default, so `gps_provider` and
`mag_hardware` do not exist and restoring a config refuses them. Name the
features you need:

```sh
make HUMMINGBIRD_FC305 OPTIONS="USE_GPS USE_GPS_UBLOX USE_MAG USE_MAG_QMC5883P"
```

To find what a given aircraft needs, compare its own settings against the
built binary rather than chasing one CLI error at a time:

```sh
grep -oE '^set [a-z0-9_]+' diff-all.txt | sed 's/^set //' | sort -u > want.txt
strings obj/main/*.elf | sort -u > have.txt
comm -23 want.txt have.txt
```

The config submodule nests by manufacturer, so the board above lives at
`src/config/configs/HBRD/HUMMINGBIRD_FC305`, not at a flat path. Looking for
a flat one finds nothing and tempts you into an older config branch, whose
copy of this board was missing three gyro drivers.

## Flashing

`make dfu_flash` wants the python `intelhex` package. Without it:

```sh
arm-none-eabi-objcopy -I ihex -O binary obj/betaflight_*.hex fw.bin
dfu-util -a 0 -D fw.bin -s 0x08000000:leave
```

Enter the bootloader with `bl` on the CLI. On a direct Mac port, hold BOOT if
the download stalls.

## After A Version Bump

Restoring a `diff all` across releases loses settings that used to be
defaults, silently. In 2026.12 the serial ports moved from `serial <id>
<mask>` to per-function settings (`msp_N_uart`, `vtx_uart`,
`esc_sensor_uart`), and a diff taken before the bump carries no port
assignments at all, so they have to be set by hand afterward.
