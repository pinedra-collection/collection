    /* a picture in Plants vs. Zombies' main.pak: an entry before it, every byte XORed with F7h */
    {
        static buf b;
        static const char *nm[] = { "images\\other.png", "images\\TitleScreen.jpg" };
        membuf png = { 0 };
        uint8_t rgb[16 * 12 * 3];
        for (int i = 0; i < 16 * 12; i++)
            rgb[3 * i] = 40, rgb[3 * i + 1] = 160, rgb[3 * i + 2] = 60;
        stbi_write_png_to_func(mem_put, &png, 16, 12, 3, rgb, 16 * 3);
        b.n = 0;
        wbytes(&b, "\xc0\x4a\xc0\xba\0\0\0\0", 8);
        for (int i = 0; i < 2; i++) {
            w8(&b, 0), w8(&b, (int)strlen(nm[i])), wbytes(&b, nm[i], (int)strlen(nm[i]));
            w32(&b, i ? (unsigned)png.n : 5), w32(&b, 0), w32(&b, 0);
        }
        w8(&b, 0x80), wbytes(&b, "other", 5), wbytes(&b, png.b, png.n);
        for (size_t i = 0; i < (size_t)b.n; i++)
            b.b[i] ^= 0xf7;
        free(png.b);
        mkdirs("pvz");
        put_file("pvz/main.pak", b.b, b.n);
        if (make("pvz", "pvz"))
            check("pvz", px, 0.5f, 0.5f, 40, 160, 60, 2);
    }
