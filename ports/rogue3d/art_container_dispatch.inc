    else if (!strcmp(name, "backdrop/title") && !fstat(fileno(f), &st) && st.st_size == 31670192) {
        *n = 61819;
        r = read_at(f, 29020944, *n);
    }
