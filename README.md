# G615Setup

[![Offline checks](https://github.com/alexsalehi11/G615Setup/actions/workflows/checks.yml/badge.svg)](https://github.com/alexsalehi11/G615Setup/actions/workflows/checks.yml)

A two-mode UEFI setup launcher for the **ASUS ROG Strix G16 G615JPR**. One menu, two version-specific builds. This is a separate project from [G615UV Boot Studio](https://github.com/alexsalehi11/G615UV), which applies a profile at boot.

| Menu | Function | What changes |
| --- | --- | --- |
| 1 | Hidden BIOS menus | Opens the firmware’s own Setup interface with additional navigation entries. |
| 2 | Extended undervolt range | Opens the standard Setup interface with a wider negative core-offset input range. The original sign restriction remains in place. |
| 0 | Exit | Returns control to firmware. |

There is no automatic selection. Option 2 changes the **editor limit** in memory. It does not apply an offset, disable CPU undervolt protection or guarantee that a value will be accepted. The 255 mV field ceiling is not a tuning recommendation.

## Compatibility

| Exact firmware ID | Source | Output |
| --- | --- | --- |
| G615JPR.320 | [v13](src/320/) | `build/320/G615Runtime-v13.efi` |
| G615JPR.321 | [v14](src/321/) | `build/321/G615Runtime-v14.efi` |

Both builds check the machine identity and expected firmware layout. The menu choices select features, not BIOS versions. A similarly named laptop or another firmware revision is outside the supported target list.

**Experimental, source only.** No firmware update, USB installer or signed boot package is supplied. The launcher uses native OEM routines and temporarily modifies loaded Setup data in RAM. It attempts to restore those changes on return. Settings you save in Setup can persist. An invalid configuration can prevent startup or cause data loss. Review your recovery options before changing firmware settings. Keep boot protections and recovery keys under your own control.

## Build and check offline

Use Windows x64, PowerShell 7, [Zig 0.13.0](https://ziglang.org/download/) and the [EDK II stable 202502](https://github.com/tianocore/edk2/tree/edk2-stable202502) source tree. Set the two variables below to your local paths. The EDK II directory must contain MdePkg/Include.

```powershell
$zig = (Get-Command zig.exe).Source
$edk = (Resolve-Path ../edk2-edk2-stable202502).Path
./Test.ps1 -ZigPath $zig -Edk2Path $edk
```

To build just one target, run `./Build.ps1 -Bios 321 -ZigPath $zig -Edk2Path $edk` or select 320. Build output is local and ignored by Git. Neither command installs or boots an EFI application.

The offline checks exercise 234 parser cases and 10 synthetic SMBIOS cases per target, including mismatched models, versions and missing records. They also inspect each output’s PE architecture, UEFI subsystem and menu text. The parser fixture tests reference data in isolation. It does not execute the live Setup route.

## Validation limits

The original v13 and v14 source trees were checked against their source manifests. Before correcting a stale diagnostic label, the rebuilt 321 image matched the archived v14 image except for the PE timestamp. The 320 rebuild differed from the archived v13 binary beyond its timestamp. Neither archived binary is included. Neither public build has been boot-tested as part of this release.

The program requires a writable `G615-Logs` directory on its own volume. It records diagnostic details in numbered files and stops if it cannot initialize logging. Treat these logs as private. Do not attach raw logs, machine identifiers, recovery material, or firmware images to issues.

## Contributing

Include the model, BIOS revision, launcher version, selected mode and exact symptom in reports. State whether the observation came from a host test or hardware. Keep target-specific changes separate and preserve the refusal paths for unsupported systems.

The original project code uses the [MIT license](LICENSE). See [NOTICE](NOTICE.md) for third-party material and compatibility references.
