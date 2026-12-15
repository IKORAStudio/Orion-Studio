#ifndef ORION_RUNTIME_H
#define ORION_RUNTIME_H

// Runtime C kecil untuk program Orion. Ditulis oleh orion.exe ke orion_runtime.c
// lalu di-link bersama output.ll. Semua string Orion berupa UTF-8 yang diakhiri NUL.
namespace Orion {

inline const char* RuntimeSource = R"ORION_RT(
#include <stdlib.h>

/* Panjang string dalam code point Unicode (byte lanjutan 10xxxxxx tidak dihitung). */
int orion_str_len(const char* s) {
    int n = 0;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

/* Code point -> string UTF-8 baru (heap). Code point 0 atau tidak valid menghasilkan "". */
char* orion_char_to_str(int cp) {
    char* b = (char*)malloc(5);
    int n = 0;
    if (!b) exit(1);
    if (cp > 0 && cp < 0x80) {
        b[n++] = (char)cp;
    } else if (cp >= 0x80 && cp < 0x800) {
        b[n++] = (char)(0xC0 | (cp >> 6));
        b[n++] = (char)(0x80 | (cp & 0x3F));
    } else if (cp >= 0x800 && cp < 0x10000) {
        b[n++] = (char)(0xE0 | (cp >> 12));
        b[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        b[n++] = (char)(0x80 | (cp & 0x3F));
    } else if (cp >= 0x10000 && cp <= 0x10FFFF) {
        b[n++] = (char)(0xF0 | (cp >> 18));
        b[n++] = (char)(0x80 | ((cp >> 12) & 0x3F));
        b[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        b[n++] = (char)(0x80 | (cp & 0x3F));
    }
    b[n] = 0;
    return b;
}

/* Jika s berisi tepat satu code point UTF-8 yang valid, kembalikan nilainya; selain itu -1.
   Menolak string kosong, byte tidak valid, overlong, surrogate, dan nilai > U+10FFFF. */
int orion_utf8_single(const char* s) {
    const unsigned char* p = (const unsigned char*)s;
    unsigned c = p[0], cp, min;
    int need, i;
    if (c == 0) return -1;
    if (c < 0x80) return p[1] == 0 ? (int)c : -1;
    if (c >= 0xC2 && c <= 0xDF)      { need = 1; cp = c & 0x1F; min = 0x80; }
    else if (c >= 0xE0 && c <= 0xEF) { need = 2; cp = c & 0x0F; min = 0x800; }
    else if (c >= 0xF0 && c <= 0xF4) { need = 3; cp = c & 0x07; min = 0x10000; }
    else return -1;
    for (i = 1; i <= need; i++) {
        if ((p[i] & 0xC0) != 0x80) return -1;
        cp = (cp << 6) | (p[i] & 0x3F);
    }
    if (p[need + 1] != 0) return -1;
    if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return -1;
    return (int)cp;
}
)ORION_RT";

} // namespace Orion

#endif // ORION_RUNTIME_H
