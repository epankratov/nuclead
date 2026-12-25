# nucled 0.3

FreeBSD ACPI WMI driver tested on Intel NUC7i3BN. The firmware on this board dispatches WMAA method 1 to GLED and method 2 to SLED. Matching the GUID alone does not establish protocol compatibility.

From this directory, build with `make -j2`. For installation and boot setup see the [main README](../README.md). To test an uninstalled module as root when no copy is loaded:

```sh
kldload ./nucled.ko
sysctl dev.nucled
```

## Manual control

Enable SW Control in firmware for the LED you want to use. Stop any daemon managing that LED. Save its current settings before writing. Values can persist across reboots.

```sh
sysctl dev.nucled.0.ring=25,4,6
sysctl dev.nucled.0.button=100,4,2
```

Each write contains three decimal integers separated by commas without spaces. Brightness is 0–100 and behavior is 1–7. Mode 4 is steady. Mode 0 may appear on first read but cannot be written back.

| Code | Ring | Power button |
| ---: | --- | --- |
| 0 | Off | Off |
| 1 | Cyan | Blue |
| 2 | Pink | Amber |
| 3 | Yellow | Undocumented |
| 4 | Blue | — |
| 5 | Red | — |
| 6 | Green | — |
| 7 | White | — |

The firmware validates each field separately. Read back all three fields after a failed write. A successful readback confirms firmware state, not electrical continuity.

See [nucled.h](nucled.h) for limits and status codes. Run `make test` from the repository root to exercise the parser in user space.
