# Using both tools on one USB

Use a spare drive and keep a working Windows Boot Manager entry. This is an experimental source build. An unstable voltage profile can corrupt data. Keep your normal boot path available even after successful tests.

1. Extract [G615Setup](https://github.com/alexsalehi11/G615Setup/releases/latest) and [G615UV](https://github.com/alexsalehi11/G615UV/releases/latest) into separate folders on your PC. Start each Setup.cmd as a regular user.
2. In G615Setup choose **C** to copy to an existing removable FAT32 data volume. **F** requests an optional Windows quick format first. **Formatting erases all files on that volume**, including an earlier UV installation. Back up the entire stick, disconnect other removable drives and verify the letter, label, size and disk number. Formatting requires a single existing USB data partition from 512 MiB to 32 GiB, administrator confirmation and a typed erase phrase. It never repartitions a disk. If Windows cannot verify the device or encryption status, stop and use a prepared FAT32 stick.
3. On the supported G615JPR running BIOS 321, choose **U** in G615UV. Select the same drive and confirm COPY. Each tool owns a separate path. Repeat in either order without formatting. Identical files are verified again. A different loader or package stops the copy. Back up earlier versions and use a clean target for a changed build. Never delete an unknown bootloader.
4. Select the USB once from the firmware boot menu. On 321, choose **1** or **2** for the two Setup interfaces, **3** to run the separate UV application and start Windows, or **0** to exit. Option 3 only appears before entering a Setup interface. Restart before switching from firmware editing to UV. Only use a stick you control. The menu does not authenticate the sibling binary itself. Firmware image policy still applies.
5. BIOS 320 supports only the two Setup interfaces. UV requires BIOS 321, i9-14900HX, 24 cores and 32 threads. USB handoff requires firmware to expose the USB device path and exactly one eligible NVMe GPT system partition with Windows Boot Manager. RAID/VMD, missing partition protocols and multi-boot layouts may prevent handoff. If loading fails, remove the stick and boot Windows directly.

| File | Purpose |
| --- | --- |
| EFI/BOOT/BOOTX64.EFI | G615Setup removable launcher |
| EFI/G615UV/uv.efi | Optional UV app |
| EFI/G615UV/uv.cfg and uv.skin | Local profile and artwork |

## Install UV on the PC instead

Choose **P** in G615UV. Review the target and confirm INSTALL PC in the administrator window. Setup checks for a unique Windows GPT EFI system partition, Windows Boot Manager and enough room to leave 64 MiB free. It stages the three files together, checks their hashes and renames the directory into place. It never formats this partition or changes the boot order.

Copying the files does **not** enable automatic startup. If your firmware offers a one-time EFI file picker, choose **EFI/G615UV/uv.efi**. Otherwise use the shared USB menu. Keep normal Windows Boot Manager as the default. To stop using UV, boot Windows directly. To remove an unused copy, back it up and remove only the G615UV folder you created after confirming nothing boots from it.

## Secure Boot and BitLocker

These builds are unsigned. Secure Boot may reject either application. Prefer keeping it enabled and using preview mode or an image approved by your device administrator. We have no verified hidden-menu enrollment procedure for this model. Do not clear Secure Boot keys or the TPM, import someone else's keys or trust an unknown image.

Before changing boot settings, check Device Encryption or BitLocker. Verify access to the [matching recovery key](https://support.microsoft.com/en-us/windows/security/encryption/find-your-bitlocker-recovery-key) on another device, away from the test USB. Boot changes can trigger recovery. Never share the key in an issue. On a managed PC, contact IT.

For a planned test on your own device, follow [Microsoft's BitLocker suspension and resumption guide](https://learn.microsoft.com/en-us/troubleshoot/windows-client/windows-security/suspend-bitlocker-protection-non-microsoft-updates). Suspension temporarily reduces protection. Keep the PC in your possession and check the protection state before each restart because it can resume automatically.

If you choose to temporarily disable Secure Boot, follow the [ASUS illustrated instructions](https://www.asus.com/support/faq/1050047/). With the PC off, hold F2 while powering on. Use F7 for Advanced settings if needed, then Security → Secure Boot → Secure Boot Control → Disabled. Save with F10. Menu names vary. Stop if the controls differ. After testing, remove the USB, restore Secure Boot Control to Enabled and save. Boot Windows normally, check Secure Boot State in msinfo32 and resume BitLocker protection. Verify it is on.

ASUS example screens, not photos of this specific laptop: [Advanced settings](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320162910995_ZH_1.png) · [Security](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163108307_ZH_2.png) · [Secure Boot Control](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163220279_ZH_3.png)

## Validation boundary

Automated tests use temporary folders, simulated disks and firmware services. They do not format a USB, write to a live system partition, run the ASUS firmware interface or prove that the physical PC boots.
