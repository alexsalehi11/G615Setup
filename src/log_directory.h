/* Only create the missing directory on the volume that loaded the app.
   Never overwrite a file, mount another device or continue after an I/O error. */
static EFI_STATUS ensure_log_directory(EFI_FILE_PROTOCOL *root) {
    EFI_FILE_PROTOCOL *dir = NULL;
    if (!root || !root->Open) return EFI_INVALID_PARAMETER;
    EFI_STATUS s = root->Open(root, &dir, L"\\G615-Logs", EFI_FILE_MODE_READ, 0);
    if (s == EFI_NOT_FOUND) {
        s = root->Open(root, &dir, L"\\G615-Logs",
                       EFI_FILE_MODE_CREATE | EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE,
                       EFI_FILE_DIRECTORY);
    }
    if (EFI_ERROR(s)) return s;
    if (!dir || !dir->Close) return EFI_DEVICE_ERROR;
    return dir->Close(dir);
}
