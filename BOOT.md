# Prepare a G615Setup USB

Extract the release to your PC. Start Setup.cmd as a regular user and build the launcher.

Choose **C** to copy to an existing removable FAT32 data volume. **F** requests an optional Windows quick format first. **Formatting erases all files on that volume**. Back up the entire stick, disconnect other removable drives and verify the letter, label, size and disk number. Formatting requires a single existing USB data partition from 512 MiB to 32 GiB, administrator confirmation and a typed erase phrase. It never repartitions a disk. If Windows cannot verify the device or encryption status, stop and use a prepared FAT32 stick.

Use C for repeat copies. Matching files are verified and a different bootloader is preserved. Select the stick once in the firmware boot menu. Choose 1 for hidden menus, 2 for the extended editor range or 0 to exit. This installer places only G615Setup on the stick. It supports BIOS 320 and 321 on G615JPR.

## Secure Boot and BitLocker

These builds are unsigned. Secure Boot may reject the application. Prefer keeping it enabled and using preview mode or an image approved by your device administrator. We have no verified hidden-menu enrollment procedure for this model. Do not clear Secure Boot keys or the TPM, import someone else's keys or trust an unknown image.

Before changing boot settings, check Device Encryption or BitLocker. Verify access to the [matching recovery key](https://support.microsoft.com/en-us/windows/security/encryption/find-your-bitlocker-recovery-key) on another device, away from the test USB. Boot changes can trigger recovery. Never share the key in an issue. On a managed PC, contact IT.

For a planned test on your own device, follow [Microsoft's BitLocker suspension and resumption guide](https://learn.microsoft.com/en-us/troubleshoot/windows-client/windows-security/suspend-bitlocker-protection-non-microsoft-updates). Suspension temporarily reduces protection. Keep the PC in your possession and check the protection state before each restart because it can resume automatically.

If you choose to temporarily disable Secure Boot, follow the [ASUS illustrated instructions](https://www.asus.com/support/faq/1050047/). With the PC off, hold F2 while powering on. Use F7 for Advanced settings if needed, then Security → Secure Boot → Secure Boot Control → Disabled. Save with F10. Menu names vary. Stop if the controls differ. After testing, remove the USB, restore Secure Boot Control to Enabled and save. Boot Windows normally, check Secure Boot State in msinfo32 and resume BitLocker protection. Verify it is on.

### Secure Boot screenshots

[ASUS example screens](https://www.asus.com/support/faq/1050047/) may differ from your G615JPR firmware.

**1. Open Advanced settings with F7**

![ASUS UEFI step 1 — Open Advanced settings with F7](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320162910995_ZH_1.png)

**2. Select Security → Secure Boot**

![ASUS UEFI step 2 — Select Security → Secure Boot](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163108307_ZH_2.png)

**3. Locate Secure Boot Control**

![ASUS UEFI step 3 — Locate Secure Boot Control](https://km-ap.asus.com/uploads/PhotoLibrarys/8a53fc79-6a00-4a96-8408-a7e886967aef/20230320163220279_ZH_3.png)

## Validation boundary

Automated tests use temporary folders, simulated disks and firmware services. They do not format a USB, write to a live system partition, run the ASUS firmware interface or prove that the physical PC boots.
