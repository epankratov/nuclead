# nuclead

**NUC Light Embedded Advanced Daemon** turns the front LED ring of an Intel NUC into a CPU monitor for FreeBSD. Color shows the hottest CPU reading. Brightness tracks how busy the machine is. The power button LED stays under your control unless you explicitly enable it.

This started with a FreeBSD kernel build. Across the room, you could watch the ring go from green to yellow, pink and finally red. When it went green again, it was time to check the terminal. The first build had failed. The second took 26 minutes and finished successfully. The ring tells you when the work slows down. You still need the log to find out why.

## Hardware and software

| Component | Details |
| --- | --- |
| Test machine | Intel NUC7i3BN, Core i3-7100U, FreeBSD 15.2-RELEASE amd64 |
| [nucled](kernel/README.md) | FreeBSD kernel module 0.3, written in C. Exposes the ring and button through ACPI WMI and sysctl. |
| [nuclead](src/main.cpp) | C++20 daemon 0.2.0. Reads CPU counters and temperatures and writes only changed LED settings. |
| Build tools | FreeBSD base make and compilers. Building the module also requires matching kernel sources in /usr/src. |

### Hardware test results

On the NUC7i3BN running FreeBSD 15.2-RELEASE, **nuclead 0.2.0** passed configuration validation, started through rc.d and reloaded its configuration without changing PID. The daemon confirmed the reload in syslog:

```text
nuclead[33783]: Configuration reloaded
```

The kernel build described above used nuclead 0.1.1 with nucled 0.3. The ring tracked load without visible flicker and stayed red at 78 °C while cooling, as expected with 2 °C hysteresis. Pressing Ctrl+C restored the previous blinking green pattern.

Automatic startup is configured. Verification after a reboot is still pending.

Other NUC models may use different firmware commands even if their WMI GUID matches.

## Preview without touching the LEDs

Run from the repository root as a regular user. The preview needs the coretemp sensors but works without the LED module. If the temperature nodes are missing, load coretemp as root.

```sh
make -j2
make test
./nuclead --config nuclead.conf.sample --check-config
./nuclead --config nuclead.conf.sample --dry-run
```

Example from the test machine:

```text
CPU 10%  C: 44 44 40 40  max=44  ring=18,4,1
```

The last three numbers are brightness, behavior and color. The CPU percentage is the latest sample. Brightness follows a moving average, so it can lag behind a sudden load change.

## Install on FreeBSD

In the BIOS, set **Ring LED** to **SW Control**. Leave the power button setting alone unless you plan to manage that LED too. Save and reboot. Run the following as root from the project directory. Skip the module installation if the same version is already installed for your kernel.

```sh
make install-driver
make install
kldload -n coretemp
kldload -n nucled
sysctl dev.nucled.0.ring
```

Installing the driver writes to `/boot/modules`. It does not replace a module already in memory. The daemon installs in `/usr/local/sbin` with an rc.d script. Installation refreshes `/usr/local/etc/nuclead.conf.sample` and creates `/usr/local/etc/nuclead.conf` only if missing.

**First boot in SW Control:** if the ring reports `behavior=0`, the firmware cannot restore that value. Set a writable initial state before starting the daemon. For example, use a steady green ring at 25% brightness:

```sh
sysctl dev.nucled.0.ring=25,4,6
```

Check the installed configuration and run the live test:

```sh
/usr/local/sbin/nuclead --check-config
/usr/local/sbin/nuclead --foreground
```

Press Ctrl+C to stop. By default, the daemon restores the original settings on SIGINT or SIGTERM. Stop the foreground instance before starting the service.

### Start at boot

Check `sysrc kld_list` first. Append only missing modules, keeping existing entries such as i915kms. For example, if coretemp is already listed:

```sh
sysrc kld_list+=nucled
sysrc nuclead_enable=YES
service nuclead start
service nuclead status
```

## Configuration

Edit `/usr/local/etc/nuclead.conf`. See the [complete sample](nuclead.conf.sample) for defaults. Times are in milliseconds and temperatures in degrees Celsius.

| Section | Setting | Effect |
| --- | --- | --- |
| general | interval = 1000 | Sampling interval, 100–60000 ms |
| general | smoothing = 0.35 | Weight of the newest load sample, greater than 0 and at most 1 |
| general | hysteresis = 2 | Cooling margin of 0–30 °C |
| general | restore_on_exit = yes | Restore previous LED settings. Restart to change this while controlling an LED. |
| ring | enabled = yes, mode = cpu | Display CPU temperature and load |
| ring | brightness_min = 15, brightness_max = 100 | Set both to the same value for constant brightness |
| button | enabled = no, mode = static | Optional fixed power button LED. Requires SW Control for the button. |
| button | brightness = 100, behavior = solid, color = blue | Brightness 0–100, behavior solid or 1–7, color off, blue, amber or 0–3. Code 3 is experimental. |

Validate edits before reloading:

```sh
/usr/local/sbin/nuclead --check-config && service nuclead reload
```

Reload sends SIGHUP. Invalid configuration leaves the previous settings active. Check syslog for errors. Use `--config FILE` to test an alternative file.

### Temperature bands

| Setting | Enter at | Ring | Color code |
| --- | ---: | --- | ---: |
| blue | 0 °C | Blue | 4 |
| cyan | 40 °C | Cyan | 1 |
| green | 50 °C | Green | 6 |
| yellow | 60 °C | Yellow | 3 |
| pink | 70 °C | Pink | 2 |
| red | 80 °C | Red | 5 |
| critical | 90 °C | Blinking red | 5 |

Thresholds in `[temperature]` must increase strictly. Below the blue threshold the ring goes dark. On cooling, red stays on at 78 °C and gives way to pink **below** 78 °C with the default margin. The critical band is a visual warning only.

The daemon measures busy time from successive `kern.cp_times` samples, including nice, system and interrupt time. It takes the maximum of `dev.cpu.N.temperature`. On our test NUC, the ACPI thermal zone reported −273.1 °C while coretemp returned plausible readings.

## Troubleshooting

- **Status 0xE2** — check SW Control for the affected LED in firmware.
- **The values change but the ring stays dark** — test the ring in BIOS. On our unit the front microphone and LED cables had been swapped during repair.
- **Missing temperature** — check `sysctl dev.cpu.0.temperature` and whether coretemp is loaded.
- **After a kernel upgrade** — rebuild the module against matching sources before loading it.
- **Manual LED experiments** — stop the service with `service nuclead stop` before changing an LED it manages. See the [driver notes](kernel/README.md) for the wire format.

When reporting an issue, include the NUC model, BIOS version, FreeBSD version, relevant sysctl output and whether the LED responds in firmware.

## License

[BSD-2-Clause](LICENSE)
