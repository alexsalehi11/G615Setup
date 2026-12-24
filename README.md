# G615Setup

[![Offline checks](https://github.com/alexsalehi11/G615Setup/actions/workflows/checks.yml/badge.svg)](https://github.com/alexsalehi11/G615Setup/actions/workflows/checks.yml)

A two-mode UEFI setup launcher for the **ASUS ROG Strix G16 G615JPR**. The default build detects your BIOS at runtime and selects one of two independently guarded backends. This is a separate project from [G615UV Boot Studio](https://github.com/alexsalehi11/G615UV), which applies a profile at boot.

| Menu | Function | What changes |
| --- | --- | --- |
| 1 | Hidden BIOS menus | Opens the firmware’s own Setup interface with additional navigation entries. |
| 2 | Extended undervolt range | Opens the standard Setup interface with a wider negative core-offset input range. The original sign restriction remains in place. |
| 0 | Exit | Returns control to firmware. |

There is no automatic selection. Option 2 changes the **editor limit** in memory. It does not apply an offset, disable CPU undervolt protection or guarantee that a value will be accepted. The 255 mV field ceiling is not a tuning recommendation.

## Quick start on Windows x64

1. [Download the source ZIP](https://github.com/alexsalehi11/G615Setup/releases/latest) and extract it to a short writable local path. Open **Setup.cmd** as a regular user.
2. Allow the verified downloads if you need them. Setup can obtain portable PowerShell 7, Zig 0.13.0 and EDK II headers. It checks pinned SHA-256 digests before extraction. Python and a system-wide compiler are unnecessary.
3. Setup builds an unsigned x64 UEFI application and produces a local **build/Media-…** folder. The folder contains **EFI/BOOT/BOOTX64.EFI** and an empty **G615-Logs** directory. You can prepare it on another x64 Windows PC.
4. To copy to a dedicated removable FAT32 drive, select its letter and confirm the displayed target. Press Enter to keep the local folder instead. The copy verifies the destination and refuses to replace a different bootloader. Choose **C** for copy only or **F** for an optional quick format before copying. **F erases all data on the chosen USB volume.** Boot order is unchanged.

[USB instructions, Secure Boot screenshots and BitLocker precautions](BOOT.md). Repeat installs verify matching files and refuse conflicts.

The launcher checks the actual machine when it starts. Both version checks must agree on exactly one supported target before the menu opens. No release changes firmware trust settings. Use only firmware-approved applications. Keep a normal recovery path available and avoid experimenting on your only boot medium.

## Compatibility

| Exact firmware ID | Source | Output |
| --- | --- | --- |
| Auto (recommended) | [Dispatcher](src/dispatch.c) | `build/Auto/BOOTX64.EFI` |
| G615JPR.320 | [v13](src/320/) | `build/320/G615Runtime-v13.efi` |
| G615JPR.321 | [v14](src/321/) | `build/321/G615Runtime-v14.efi` |

Both builds check the machine identity and expected firmware layout. The menu choices select features, not BIOS versions. A similarly named laptop or another firmware revision is outside the supported target list.

**Experimental, source only.** The USB preparation tool builds locally. It does not include a firmware update or a signed boot package. The launcher uses native OEM routines and temporarily modifies loaded Setup data in RAM. It attempts to restore those changes on return. Settings you save in Setup can persist. An invalid configuration can prevent startup or cause data loss. Review your recovery options before changing firmware settings. Keep boot protections and recovery keys under your own control.

## Secure Boot screenshots

These [ASUS reference screens](https://www.asus.com/support/faq/1050047/) illustrate the menu path. Your G615JPR firmware may look different. Before changing settings, [check BitLocker and recovery access](BOOT.md#secure-boot-and-bitlocker).

**1. Open Advanced settings with F7**

![ASUS UEFI step 1 — Open Advanced settings with F7](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320162910995_ZH_1.png)

**2. Select Security → Secure Boot**

![ASUS UEFI step 2 — Select Security → Secure Boot](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163108307_ZH_2.png)

**3. Locate Secure Boot Control**

![ASUS UEFI step 3 — Locate Secure Boot Control](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163220279_ZH_3.png)

## Build and check offline

Use Windows x64, PowerShell 7, [Zig 0.13.0](https://ziglang.org/download/) and the [EDK II stable 202502](https://github.com/tianocore/edk2/tree/edk2-stable202502) source tree. Set the two variables below to your local paths. The EDK II directory must contain MdePkg/Include.

```powershell
$zig = (Get-Command zig.exe).Source
$edk = (Resolve-Path ../edk2-edk2-stable202502).Path
./Test.ps1 -ZigPath $zig -Edk2Path $edk
```

To build just one target, run `./Build.ps1 -Bios 321 -ZigPath $zig -Edk2Path $edk` or select 320. Build output is local and ignored by Git. Neither command installs or boots an EFI application.

The offline checks exercise 234 parser cases, 16 dispatch cases, 6 log-directory cases and 10 synthetic SMBIOS cases per target, including mismatched models, versions and missing records. They also inspect each output’s PE architecture, UEFI subsystem and menu text. The parser fixture tests reference data in isolation. It does not execute the live Setup route.

## Validation limits

Only the two exact G615JPR firmware identifiers above are recognized. The 320 and 321 reference samples each matched all nine navigation and two Setup resource checks against the corresponding offline module images. This is a static compatibility check, not a hardware boot test. A new ASUS firmware release needs its own validation. [ASUS firmware downloads](https://www.asus.com/us/supportonly/g615jpr/helpdesk_bios/).

To test staging on a disposable local folder without any USB access, run `./tests/Media.Tests.ps1`. For a noninteractive local build, pass the compiler and EDK II paths to Setup.ps1 with -NonInteractive. The optional removable-drive copy is interactive only.

The original v13 and v14 source trees were checked against their source manifests. Before correcting a stale diagnostic label, the rebuilt 321 image matched the archived v14 image except for the PE timestamp. The 320 rebuild differed from the archived v13 binary beyond its timestamp. Neither archived binary is included. Neither public build has been boot-tested as part of this release.

The launcher creates the log directory on its own volume if it is absent. It stops on read-only media or if a file blocks the directory. It records diagnostic details in numbered files and stops if it cannot initialize logging. Treat these logs as private. Do not attach raw logs, machine identifiers, recovery material, or firmware images to issues.

## Contributing

Include the model, BIOS revision, launcher version, selected mode and exact symptom in reports. State whether the observation came from a host test or hardware. Keep target-specific changes separate and preserve the refusal paths for unsupported systems.

The original project code uses the [MIT license](LICENSE). See [NOTICE](NOTICE.md) for third-party material and compatibility references.
