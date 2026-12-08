# Meridian

Meridian is a UEFI boot manager for x86_64 and AArch64 systems, descended from
RefindPlus and rEFInd. It discovers installed operating systems and EFI tools
and lets you choose which one to start.

![The Conn boot menu, ATARI theme](.github/media/conn-atari.png)

That is the Conn interface, rendered by the real engine. Nothing here is a
mockup: `make -C conn render-themes` builds the compositor as an ordinary host
program, runs it against a mock scan and writes the framebuffer out as a PNG.
The same code path draws it on hardware over GOP or UGA.

Themes are cycled with `T` at the menu. ATARI is shown above; PDP and C64
are upstream's other two. The four after them are ours, for CloudBSD
releases (see the gallery below).

| PDP | C64 |
| --- | --- |
| ![PDP theme](.github/media/conn-pdp.png) | ![C64 theme](.github/media/conn-c64.png) |

ATARI and PDP apply a scanline pass; C64 does not, because a machine that put
its text on a television had no scanlines to simulate.

### CloudBSD theme

![The Conn boot menu, CloudBSD theme](.github/media/conn-cloudbsd.png)

CloudBSD is the look of the CloudBSD release: navy ground, brand blue frame,
the two-tone "CloudBSD" wordmark top left and the CloudBSD orb head in the
menu pane. It is flat, with no scanlines. Its colours come from the CloudBSD brand
palette; `conn/core/theme_cloudbsd.c` names the source of each one. The orb
head only draws while the menu is short enough to leave its corner free.

It is the fourth theme in the `T` cycle. A release build makes it the default for a fresh install, without changing the default for anyone
else, by naming it at build time:

```
build -D CONN_DEFAULT_THEME=CLOUDBSD ...    # EDK2 firmware image
gmake -C conn THEME=CLOUDBSD render         # host render
```

Leave `CONN_DEFAULT_THEME` unset and the default stays ATARI. A theme chosen
with `T` is stored in NVRAM and wins over the build default.

### Release themes

Our four themes are rendered by the same host build, against the menu a
CloudBSD release lists (CloudBSD 16.0-CURRENT in its boot environments and one
other system); upstream's themes above keep upstream's sample menu. Run
`make render-themes` to regenerate every image.

| Theme | Look | Screenshot |
| --- | --- | --- |
| CloudBSD | navy ground, brand blue frame, orb head, flat | ![CloudBSD](.github/media/conn-cloudbsd.png) |
| HackMiami | black, steel grey and orange, official wordmark image, CRT | ![HackMiami](.github/media/conn-hackmiami.png) |
| BenderBSD | brushed steel, parchment eyes, green felt, CRT | ![BenderBSD](.github/media/conn-benderbsd.png) |
| Wickvale | an original lantern-lit pixel-quest theme, CRT | ![Wickvale](.github/media/conn-wickvale.png) |

Each theme lives in its own `conn/core/theme_*.c`, with the source of its
colours and art named in the file header. Pixel marks are `conn/art/marks/*.grid`
and pictures are PNGs, both baked into C by `conn/tools/bake_image.py`. Any of
the four can be the build default with `CONN_DEFAULT_THEME` (CLOUDBSD,
HACKMIAMI, BENDERBSD or WICKVALE).

On a firmware text console a theme can only show the 16 EFI colours. Each theme
file declares, with `CONN_THEME_CONSOLE`, the text and fill colour of each of its
eight colour roles, in the order of `CONN_THEME_COLOURS` in `conn_core.h`; a
colour that is not a role of the theme falls back to the shared accent colours,
then to light gray on black. A new theme never edits the framework for this.

## Features

Meridian inherits the rEFInd-style boot manager model and extends it with local
behavior exposed through the auto-generated `config.conf` and companion notes:

- graphical boot menu, loader scanning, manual boot stanzas, and EFI tool
  launching
- Apple firmware handling, APFS discovery/synchronisation, Apple recovery and
  hardware-test entries, CSR/SIP controls, and macOS boot argument helpers
- generic UEFI PC support, OpenCore/Clover detection, and UEFI driver loading
- Secure Boot validation support and MOK manager integration
- filesystem drivers for common non-FAT filesystems used during boot discovery
- optional NVMe, APFS, UEFI-revision, console, graphics, and NVRAM support
  paths controlled through configuration tokens
- one-shot boot override: write an entry name to `\EFI\Meridian\NextBoot`
  and the next boot defaults to it, then the file is deleted (no config edit,
  no NVRAM write)

Meridian is **not** a drop-in configuration replacement for rEFInd or
RefindPlus. Start from no config, let Meridian auto-detect the machine and write
`config.conf` from effective defaults, then edit that file if needed. If an
inherited config is present, clean it manually or delete it.

## Repository Layout

| Path | Purpose |
| --- | --- |
| `Application/` | Standalone UEFI applications, each its own `.efi`. See [Application/README.md](Application/README.md). |
| `boot/` | UEFI application entry, early globals, and ESP-layout constants only. |
| `config/` | Configuration parser, token handlers, stanzas, and config synchronisation. |
| `discovery/` | Boot-entry discovery and scanner strategies. |
| `drivers/` | UEFI/DXE driver loading support. |
| `install/` | Installer and ESP deployment helpers. |
| `kernel/` | Core runtime services used by the boot-manager loop. |
| `lib/` | Meridian-local utility library and string helpers. |
| `loaders/` | OS / EFI target launchers and loader classification. |
| `platform/` | Firmware/platform quirks and hardware/system information. |
| `policy/` | NVRAM, trust, Secure Boot, CSR, and boot-policy glue. |
| `remote/` | Optional serial/web/netboot remote access and remote boot channels. |
| `storage/` | Volumes, GPT, file I/O, and storage-facing helpers. |
| `tools/` | Local operator tools and their menus. |
| `ui/` | Display, menus, screen management, and Conn bridge. |
| `conn/` | Conn renderer, reducers, widgets, and standalone test apps. |
| `EfiLib/` | UEFI helper code inherited from the upstream family. |
| `filesystems/` | EFI filesystem drivers and imported filesystem support code. |
| `Library/` | EDK2 libraries for APFS, NVMe, logging, and related support. |
| `mok/` | Secure Boot and Machine Owner Key support. |
| `net/` | Network-related inherited support code. |
| `scripts/` | Local maintenance and build entrypoints. |


## Download

Each release attaches, per architecture (`x64` and `aarch64`):

| Asset | What it is |
| --- | --- |
| `meridian-<version>-<arch>-esp.zip` | The complete on-ESP tree. Unzip it at the root of your ESP. |
| `Meridian-<version>-<arch>.efi` | The boot manager on its own. |
| `Cydia-<version>-<arch>.efi` | Standalone pre-OS hardware diagnostic for Intel Macs. |
| `Elater-<version>-x64.efi` | Standalone pre-OS hardware diagnostic for non-Apple Intel PCs. |
| `DarkPassenger-<version>-<arch>.efi` | Standalone read-only recon for vendor firmware lockouts. |
| `SHA256SUMS` | Checksums for every asset above. |

The ESP archive is the fast path:

```sh
sudo unzip meridian-<version>-x64-esp.zip -d /boot/efi
```

That lands `EFI/BOOT/BOOTX64.EFI`, `EFI/Meridian/Meridian.efi` and the
filesystem drivers in `EFI/Meridian/fs/`. Most firmware boots the fallback path
with no further action; see [INSTALL.md](INSTALL.md) for NVRAM boot entries and
the per-OS mount recipes.

Releases are unsigned, and the binaries are not reproducible: the build folds
`__DATE__`/`__TIME__` into the menu cache fingerprint, so two builds of the same
tag differ. `SHA256SUMS` tells you the download is intact, not how it was built.
If you need Secure Boot, build and sign it yourself.

## Build

Meridian builds as an EDK2 package. Expose this checkout inside an EDK2
workspace as `MeridianPkg`:

```sh
ln -s /path/to/meridian /path/to/edk2/MeridianPkg
```

Initialize EDK2, build BaseTools, then run the wrapper from this repository:

```sh
cd /path/to/edk2
source edksetup.sh
make -C BaseTools

cd /path/to/meridian
./scripts/build.sh --workspace /path/to/edk2 --arch X64 --target DEBUG
```

The wrapper is intentionally strict: it validates that the EDK2 workspace exposes
this checkout as `MeridianPkg` before invoking `build`.

## Install

Installing a built Meridian is essentially copying `Meridian.efi` to the
firmware fallback path and keeping Meridian's home under `\EFI\Meridian\`:
`config.conf`, boot-time `fs/` and `drivers/`, optional local `tools/`, and
optional remote-access `remote/`.

See `INSTALL.md` for the full ESP layout, copy commands, and per-platform boot
registration (fallback `BOOTX64.EFI`, Linux `efibootmgr`, macOS `bless`).

**Coexisting with OpenCore (hackintosh):** Meridian is the primary loader and
OpenCore is a chainload target beneath it -- install Meridian at the fallback
`\EFI\BOOT\BOOTX64.EFI` and keep OpenCore at `\EFI\OC\OpenCore.efi`. Meridian
then auto-presents a single **macOS (via OpenCore)** entry that chainloads
OpenCore (which supplies the kext/SMBIOS injection macOS needs). Do not run the
reverse (OpenCore → Meridian): a re-launch of OpenCore returns
`EFI_ALREADY_STARTED`, so when Meridian detects it was chainloaded *by* OpenCore
it suppresses that entry. See `INSTALL.md` §3b.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development setup and checks.

## Provenance And Configuration Policy

Meridian uses `config.conf` as its configuration file and generates one from
effective defaults when it is missing. A missing or deleted config is a
supported, first-class path: Meridian auto-detects entries, writes a starter
config, and keeps booting with in-memory defaults if the ESP is read-only.

Meridian does not preserve stale rEFInd/RefindPlus config-token compatibility.
Clean inherited configs against the generated Meridian file, or delete them and
let auto-detection take over.

## Contributing

Read `CONTRIBUTING.md` before larger changes. Keep changes small, keep imported
code separate from local Meridian behavior, run `./scripts/check.sh`, and avoid
mass-reformatting unrelated files.
