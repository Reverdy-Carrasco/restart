# restart

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3). Save your power switch: hold SHIFT and press COM twice to restart.

![The countdown: RESTART? RELEASE SHIFT TO ABORT](docs/images/countdown.png)

*Captured in the op1emu emulator.*

## Use

1. Hold SHIFT and press COM: the COM screen opens.
2. Press COM again: the countdown starts.
3. Keep holding SHIFT for three seconds.

Let go of SHIFT before the end to cancel.

**Let go of COM before the end:** a unit that starts with COM held opens its bootloader.

- The unit shuts down as at a normal power off: the tape stops and is saved. A take that is still being recorded is lost, so press STOP first.
- In disk or MTP mode, nothing happens. Eject first.
- If you use the power switch during the countdown, the normal power off takes over.

## Install

The pack needs open-field's base pack (`base.pack`).

1. Copy [`out/restart.pack`](out/restart.pack) into `packs/`, in disk mode.
2. Restart the unit.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 3, 28 December 2026. Validated on an OP-1 Field.** Also checked in the [op1emu](https://github.com/atticusmas/op1emu) emulator with base 88, alone and next to seven other packs.

## How it works

The pack changes no place of the firmware. It uses these parts of OS 1.7.3:

| Address | Role |
|---|---|
| `0x8fc62fc4`, `0x8fc62fb0` | Show and hide the unit's own power-off notice |
| `0x84c9b3e4`, `0x84c9b3e8` | Whether it is shown, and its time (1024 per second) |
| `0x8fc3a436` | Sets the text of a label |
| `0x8c0df868` | Restarts the unit |

The countdown is the unit's own notice. The pack makes its time run twice as fast, so it goes from 0 to 6 in three seconds, and paints its two texts over the notice's.

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/restart/` into its `examples/`, then:

```bash
python3 -I tools/pack_build.py card \
    --recipe examples/restart/recipe.json \
    --out examples/restart/restart_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/restart/recipe.json \
    --profile profiles/op1f-1.7.3.json \
    --out out/restart.pack
```

`words.h` holds the two texts; `make_words.py` generates it (needs `cairocffi`).

Built with open-field commit `da7af42` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
