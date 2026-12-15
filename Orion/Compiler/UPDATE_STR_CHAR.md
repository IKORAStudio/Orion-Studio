# Update OrionAlpha: dukungan field `str` dan `char`

Update ini melanjutkan milestone class sebelumnya yang hanya mendukung field `int`.

## Yang sudah ditambahkan

- Deklarasi field class dengan tipe `int`, `str`, dan `char`.
- Assignment string, misalnya `profil1.nama = "OrionOS";`.
- Assignment karakter, misalnya `profil1.inisial = 'O';`.
- Membaca kembali ketiga tipe field, misalnya `profil1.nama`, `profil1.umur`, dan `profil1.inisial`.
- `Console::println(...)` memilih format cetak berdasarkan tipe nilai: `%s` untuk string, `%d` untuk integer, dan `%c` untuk karakter.
- Literal karakter mendukung escape dasar: `\\n`, `\\t`, `\\r`, `\\\\`, `\\'`, dan `\\0`.
- String literal mendukung escape dasar: `\\n`, `\\t`, `\\r`, `\\\\`, dan `\\"`.
- Compiler memeriksa kesesuaian tipe ketika nilai di-assign ke field class.

## Yang belum didukung di milestone ini

- Penggabungan string dengan operator `+`.
- Deklarasi variabel lokal bertipe eksplisit seperti `str nama;` atau `char huruf;` (jalur yang didukung saat ini adalah inferensi melalui `let`, misalnya `let nama = "OrionOS";`).
- Unicode multi-byte sebagai satu nilai `char`.
- Metode di dalam class, constructor, serta aturan akses lanjutan.

## Cara menguji

File `test_class_str_char.orion` berisi tes untuk field `str`, `int`, dan `char`. Dari folder yang memuat compiler dan file tersebut, jalankan:

```powershell
.\\orion.exe test_class_str_char.orion
.\\output.exe
```

Output yang diharapkan:

```text
OrionOS
42
O
```

Jalankan juga tes lama `test_class.orion` untuk memastikan dukungan `int` tetap berfungsi. Catatan: paket ini sudah diperbarui pada level source, tetapi kompilasi native perlu diverifikasi di lingkungan LLVM yang digunakan untuk membangun OrionAlpha.
