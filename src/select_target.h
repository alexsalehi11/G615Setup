static int select_target(int v320, int v321) {
    if (v320 == 1 && v321 == 0) return 320;
    if (v320 == 0 && v321 == 1) return 321;
    return 0;
}
