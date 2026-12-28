static int saveFile(const char *path, const char *temp, const void *buf, size_t size) {
    FILE *f = fopen(temp, "wb");
    if (f) {
        int ok = fwrite(buf, 1, size, f) == size;
        if (fclose(f) == 0 && ok && rename(temp, path) == 0) return 1;
        remove(temp);
    }
    fprintf(stderr, "Could not save %s. Keeping the record in memory.\n", path);
    return 0;
}
