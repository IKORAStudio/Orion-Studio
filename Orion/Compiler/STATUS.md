# Orion — Status Fitur (Tahap 0–6)

Lingkungan: MSYS2 MINGW64. Build: `./build.sh`; test: `./run_tests.sh`.
File legacy `AST.h`, `Lexer.h`, `Token.h`, `math.cpp` tidak dipakai `main.cpp` (compiler memakai `Parser.h` + `CodeGen.h`).

## Audit (sebelum Tahap 1)
| Fitur | Status |
|---|---|
| Lexer/parser (module, use, func-class, entry, let, openClass, println, member) | Implemented |
| Class: field int/str/char, public/private | Implemented |
| openClass, field assign/read, cek tipe assign | Implemented |
| Duplicate field (parser), undefined field, private (codegen) | Implemented (undefined/private tanpa nomor baris) |
| Object field isolation (alloca per objek) | Implemented, Needs Verification (belum dibuild di sandbox) |
| Escape string/char + validasi escape | Implemented |
| Concat `+` (str/int/char) | Implemented, Needs Verification |
| println int/str/char | Implemented, Needs Verification |
| if/else | Implemented di Tahap 2 (sebelumnya hanya AST) |
| for | Partially (AST+codegen ada, parser belum) |
| const, explicit conversion | Implemented di Tahap 2 |
| method di dalam class | Implemented di Tahap 3 |
| io `?()`, `-> io {}`, deklarasi bertipe | Implemented di Tahap 4 |
| str length/compare, Unicode, validasi char/escape | Implemented di Tahap 5 (validasi char satu byte dan escape sudah ada sebelumnya) |
| diagnostik: format Error/Class/Location, baris:kolom akurat | Implemented di Tahap 6 |

## Tahap 1 (selesai di level source)
- A.1 Field initialization: `str nama = "Unknown";` — hanya literal sesuai tipe (int termasuk negatif, str, char).
- A.2 Undefined field: error + nama class, objek, dan nomor baris.
- A.3 Duplicate field: ditolak di parser dan di codegen.
- A.4 Akses: tanpa label = public; `private:` ditolak dari luar class (method akan boleh di Tahap 3).
- A.5 Isolation: tiap `openClass` punya storage sendiri.
- A.6 Default initialization: field tanpa nilai awal → int `0`, char `'\0'`, str `""` (bukan null).
  Sebelumnya str default = null pointer.

## Tahap 2 (selesai di level source, belum diuji di LLVM)
- B.1 Scope: tiap blok `{}` membuka scope; nama dari blok hilang setelah `}`. Pencarian: scope terdalam dulu.
  Deklarasi ulang di scope yang sama = error; di scope dalam = shadow. Variabel dan objek berbagi satu ruang nama.
- B.2/B.5 Tipe: tipe ekspresi dihitung dari nilai: `int`, `str`, `char`, `bool`. Aturan operator:
  - `+ - * /` hanya int×int → int; `+` dengan salah satu operand `str` → concat (str).
  - `== != < > <= >=` untuk tipe yang sama (int/char; bool hanya `==`/`!=`) → bool. Perbandingan `str` ditolak (Tahap 5).
  - `&& ||` untuk bool×bool (kedua sisi selalu dievaluasi, tanpa short-circuit); `!` untuk bool.
  - `println(bool)` mencetak 0/1.
  - Tipe tidak cocok → error dengan nama operator, tipe, dan baris. `char + int` kini ditolak (sebelumnya menghasilkan IR tidak valid).
- B.3 Konversi: `to_str(int|char|bool|str)`, `to_int(int|char|bool|str)`. `to_int("teks")` memakai `atoi` (teks tidak valid → 0);
  versi tervalidasi menyusul di Tahap 4. `to_float` belum ada.
- B.4 `const let x = ...;` dan `const x = ...;`. Assignment variabel `x = ...;` ditambahkan (cek tipe + cek const).
- Tambahan: parser `if / else if / else` (`->` opsional), operator pembanding dan logika. Literal desimal (float) kini error jelas karena float belum didukung.

## Tahap 3 — Method class (selesai di level source, belum diuji di LLVM)
- Sintaks: `func nama([tipe param, ...]) -> void { ... };` di dalam class (`;` dan `->` sebelum `{` opsional).
  Parameter bertipe `int`, `str`, `char`. Tipe kembalian yang didukung baru `void` (selain itu error jelas).
- Pemanggilan: `objek.method(args);` sebagai statement. Memakai data milik objek yang dipanggil (pointer objek dikirim sebagai `self`).
  Method tidak bisa dipakai di dalam ekspresi (`let x = p.m();` ditolak).
- Field diakses langsung lewat nama (`nama`, `umur`) dan dapat di-assign (`umur = umur + 1;`) dengan cek tipe.
- Resolusi nama dalam method: variabel lokal / parameter dulu, baru field class. Variabel entry main tidak terlihat.
  Lokal yang bernama sama dengan field menyembunyikannya (field tetap tidak berubah).
- Akses: field dan method `private:` boleh dipakai dari dalam method class itu sendiri, ditolak dari luar.
- Pemeriksaan: method tidak ditemukan, jumlah dan tipe argumen, method/field kembar, method bernama sama dengan field, parameter kembar.
- Perbaikan: `printf` kini didaftarkan sebelum deklarasi class (body method boleh memakai `Console::println`).
- Belum ada: constructor, tipe kembalian non-void / `return`, pemanggilan method dari method lain tanpa objek, overloading.

## Tahap 4 — Input / Output (selesai di level source, belum diuji di LLVM)
Syarat: `use Console::IO` (tanpa itu `?` dan `-> io` ditolak saat parsing).
- `?("prompt")` / `?()`: prompt dicetak tanpa newline dan di-flush, lalu program menunggu satu baris. Prompt harus `str`.
- Tipe hasil mengikuti konteks: `int x = ?(..)`, `char c = ?(..)`, `str s = ?(..)`, assignment ke variabel/field (`p.umur = ?(..)`,
  `umur = ?(..)` di dalam method), argumen method, dan blok io. Tanpa konteks tipe (`let x = ?(..)`) hasilnya `str`.
  Tipe selain int/str/char (mis. bool) ditolak saat kompilasi.
- Deklarasi bertipe eksplisit ditambahkan: `int x = ...;`, `str s = ...;`, `char c = ...;`, `const int x = ...;` (nilai awal wajib; tipe dicek).
- `openClass::Kelas as obj -> io { field = ekspresi; ... };`: objek dibuat (nilai awal/default), lalu baris dijalankan berurutan
  dan hanya menulis ke objek itu. Field dicek (tidak ada → error, private → error, tipe salah → error). `;` setelah `}` wajib.
- Aturan input (semua tipe), ditentukan di runtime:
  - Input tidak valid → pesan error, prompt diulang. EOF / stdin gagal dibaca (tanpa data) → pesan error dan program berhenti (exit 1).
  - `int`: tanda +/- opsional lalu digit saja; kosong, spasi di depan/belakang, `123abc`, dan nilai di luar rentang int 32-bit ditolak. Tidak pernah diubah menjadi 0.
  - `char`: tepat satu karakter (satu byte ASCII; Unicode menyusul di Tahap 5).
  - `str`: tidak boleh kosong (kosong → diminta ulang).
  - Baris lebih dari 1023 karakter ditolak dan diminta ulang. Karakter CR diabaikan (input CRLF aman). Baris terakhir tanpa newline diterima.
  - Semua pesan dicetak ke stdout.
- Tidak ada password masking: karakter yang diketik tetap terlihat, jadi input password TIDAK aman dari sisi tampilan.
- Tidak dicakup: `to_int(?(..))` memakai `atoi` lunak (input dibaca sebagai str); gunakan `int x = ?(..)` untuk input ter-validasi.
- Contoh `func Main() { ... }` pada draft belum ada; titik masuk tetap `entry main()`.

## Tahap 5 — String & Character (selesai di level source, belum diuji di LLVM)
Perubahan arsitektur: ditambah runtime C kecil (`Runtime.h`, ditulis `orion.exe` ke `orion_runtime.c` lalu di-link:
`clang output.ll orion_runtime.c -o output.exe`). `build.sh` tidak berubah. Runtime berisi `orion_str_len`, `orion_char_to_str`, `orion_utf8_single`.
- C.5 Unicode: `char` kini satu code point Unicode (tipe LLVM `i24`, bukan 1 byte). Literal `'é'`, `'→'`, `'😀'` valid.
  Dicetak / digabung ke string sebagai UTF-8. `to_int(c)` = code point (`'é'` → 233). Perbandingan char memakai nilai code point.
  `char` bernilai 0 (default) tampil sebagai string kosong (bukan byte NUL).
  Input `char`: tepat satu code point UTF-8 valid (`é` diterima; `éa`, kosong, byte tidak valid ditolak dan diminta ulang).
  Isi literal string juga harus UTF-8 valid.
- C.2 Panjang string: `len(s)` → int = jumlah code point Unicode (bukan byte): `len("héllo")` = 5.
- C.3 Perbandingan string: `== != < > <= >=` membandingkan isi (strcmp); urutan = urutan byte UTF-8 = urutan code point.
  Operand harus sama-sama `str`.
- C.4 Validasi char: `'AB'`, `''`, byte UTF-8 tidak valid, surrogate, urutan terpotong ditolak dengan pesan dan nomor baris.
- C.6 Validasi escape: string: `\n \t \r \\ \"`; char: `\n \t \r \\ \' \0`. Escape lain (termasuk `\"` di char dan `\'` di string) → error.
- Contoh login lengkap dari target program kini menjadi test (`target_program_*`).
- Tidak dicakup: escape `\u{...}`, normalisasi Unicode, kolom pada pesan error (Tahap 6).

## Tahap 6 — Diagnostik (selesai di level source)
Format seragam untuk SEMUA error (lexer, parser, codegen, dan error `orion.exe` sendiri), dicetak ke stderr:
```
Error: <deskripsi>
Class: <nama class>                  <- hanya jika error berkaitan dengan class
Location: <file>:<baris>:<kolom>     <- hanya jika lokasi diketahui; tidak pernah dikarang
```
- Kolom 1-based, dihitung dalam code point Unicode (karakter multibyte = 1 kolom), tab = 1 kolom. `<file>` = path seperti diberikan di command line.
- `Class:` muncul untuk: field/method tidak ditemukan atau private, tipe field/argumen tidak cocok, class tidak ditemukan/ganda,
  deklarasi field/method ganda, dan SEMUA error di dalam body class/method (parse maupun codegen). Tidak muncul untuk error di `entry main`.
- Lokasi menunjuk bagian yang salah, bukan sekadar baris:
  - nama yang tidak dikenal / ganda / const diubah → pada nama itu; field/method tidak ada → pada nama field/method (bukan objeknya)
  - tipe tidak cocok pada assignment/deklarasi → awal ekspresi nilai (bukan nama variabel); operator salah tipe → pada operatornya
  - argumen salah tipe → pada argumennya; kondisi `if` salah tipe → awal kondisi; `len(...)`/prompt `?` salah tipe → pada argumennya
  - `;` yang hilang → tepat setelah token terakhir pernyataan (tempat `;` seharusnya)
  - `{` tanpa `}` sampai akhir file → pada `{` pembukanya (blok, entry main, class, blok io)
  - lexer: kutip string/char pembuka (tidak ditutup, baris baru), karakter berlebih pada `'AB'` (pada `B`), `\` pembuka escape tidak dikenal, byte UTF-8 rusak (pada byte itu)
- Tambahan: literal int di luar 32-bit ditolak dengan lokasi (sebelumnya terpotong diam-diam; `-2147483648` tidak bisa ditulis sebagai literal), literal angka sangat besar ditolak.
- `orion.exe` kini keluar dengan kode 1 jika `clang` gagal (sebelumnya 0).
- Struktur: `Diagnostics.h` (SourceLoc, OrionError, FormatDiagnostic); setiap node AST membawa `loc` (lokasi utama) dan `start` (awal ekspresi).
- Pesan lama dipertahankan; yang berubah hanya prefiks (`Compiler Error:`, `Syntax Error (baris N):`, `Lexer Error (baris N):`, `(baris N)`) yang digantikan format tiga baris.
- Test: `tests/diag/` (60 test; stderr dibandingkan PERSIS, lokasi dihitung dari posisi teks sumber oleh `tests/gen_diag.py`, bukan dari output compiler)
  dan `tests/diagnostics_test.cpp` (unit test format: kombinasi Class/Location ada atau tidak).
- Tidak dicakup: kutipan baris kode + tanda panah (`^`) di bawah error; peringatan (warning) non-fatal; pelaporan beberapa error sekaligus (compiler berhenti pada error pertama).

## Verifikasi
Tahap 0–1: diverifikasi pengguna di MSYS2 MINGW64 (semua test lulus).
Tahap 2: diverifikasi pengguna (33 test lulus).
Tahap 3: diverifikasi pengguna (51 test lulus).
Tahap 4: diverifikasi pengguna (77 test lulus).
Tahap 5: diverifikasi pengguna (101 test lulus setelah menghapus `neg/str_compare` yang usang).
Tahap 6: diverifikasi di luar LLVM memakai mock LLVM bertipe (`mock/`): Parser + CodeGen asli dijalankan pada seluruh test (100 test lama + 60 test diag, stderr persis). Mutation test: 7 mutan lokasi/format terdeteksi, mutan netral tidak.
Yang TIDAK dicakup mock: kebenaran penggunaan API LLVM asli. Build dan `./run_tests.sh` di MSYS2 tetap diperlukan.
`mock/` bersifat opsional (butuh g++ saja): `g++ -std=c++17 -I mock -I . -o mock/drv mock/driver.cpp && bash mock/check.sh && bash mock/diag_check.sh`.
Test runtime EOF ada di `tests/rt_fail/`; input test di berkas `.input`; expected output input dihasilkan dari simulasi aturan di atas.

## Berikutnya
Semua tahap pada rencana awal (0–6) sudah dikerjakan. Ide lanjutan: `return` dan tipe kembalian method, loop `for`/`while`, float, kutipan baris kode pada error.
