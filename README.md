
# Orion Studio

![Orion Preview](Assets/preview.png)

**Orion** (*Ontological Rapid-Instruction Object-Network*) is a unique programming language project designed not to replace existing programming languages from scratch, but rather to serve as a piece of art.

Its core purpose is to simplify rigid programming language structures by infusing them with philosophical nuances, while maintaining a programming approach similar to C.

---

# Orion Studio 1.0

**Code version:** `Anthony`

## 1. Formal Specification: Orion EBNF

Berikut adalah simbol-simbol yang digunakan dalam spesifikasi formal EBNF Orion:

| Simbol | Keterangan |
|---|---|
| `=` | Definisi aturan |
| `,` | Konkatenasi |
| `\|` | Pilihan (alternatif / OR) |
| `[...]` | Opsional (0 atau 1 kali) |
| `{...}` | Repetisi |
| `"..."` | Simbol terminal |
| `;` | Akhir dari aturan EBNF |

## 2. Orion Standard Library

Berikut adalah beberapa komponen yang tersedia dalam Orion Standard Library:

| Sintaks | Fungsi |
|---|---|
| `Console::Orion` | Header dari Orion Standard Library. |
| `Console::println` | Perintah untuk mencetak teks ke layar. |
| `Console::cherr` | Perintah untuk menampilkan pesan error ke layar. |
| `Console::string` | Perintah untuk memanggil string. |
| `Console::vector` | Perintah untuk memanggil vector. |

**Aturan penting:** Akhiran sintaks harus menggunakan semicolon (`;`). Tanpa semicolon, kode tidak akan bekerja sesuai aturan bahasa Orion.

## 3. Module System

`module Main` merupakan perintah untuk memanggil atau menyertakan suatu perkakas ke dalam program sebelum kode dijalankan.

Dalam hal ini, `module Main` digunakan untuk memanggil perkakas atau library bawaan Orion yang menyediakan perintah-perintah untuk menangani input dan output.

Sementara itu, `use Console::Orion` merupakan perintah untuk memberitahu sistem bahwa program menggunakan fasilitas Orion.

Fasilitas tersebut mencakup:

- Menerima input dari keyboard.
- Menampilkan output ke layar.

Tanpa `module Main`, compiler tidak mengetahui definisi `Console::Orion`, `Console::println`, maupun `func`.

Compiler dapat menampilkan pesan error seperti:

```text
'Console::println' was not declared
```

atau:

```text
'println' is undefined
```

Hal tersebut terjadi karena compiler belum memperoleh definisi `Console`.

**Kesimpulan:**
- `module Main` berfungsi sebagai preprocessor directive yang dijalankan sebelum proses kompilasi.
- `Console::Orion` merupakan header dari Orion Standard Library.

---

## 4. Basic Syntax

Bahasa pemrograman Orion wajib menggunakan deklarasi `module Main` pada bagian awal program, kemudian diikuti oleh `use Console::Orion`.

### 4.1. Contoh sintaks yang benar

Berikut contoh program sederhana untuk mencetak teks ke layar:

```cpp
module Main
use Console::Orion

entry main() {
    Console::println("Hello World");
}
```

### 4.2. Contoh sintaks yang salah

```cpp
Module Main
```

Penulisan di atas tidak benar karena Orion memperhatikan penggunaan huruf besar dan kecil (*case-sensitive*).

Aturannya:
- `module` harus menggunakan huruf kecil.
- `Main` harus diawali huruf kapital.

---

## 5. Functions

### 5.1. Function dengan return value

Contoh penggunaan function untuk mengembalikan sebuah nilai bertipe `str`:

```cpp
module Main
use Console::Orion

func greet(str nama) -> str {
    return("Salve, " + nama);
}

entry main() {
    let msg = greet("Cosmos");
    Console::println(msg);
}
```

### 5.2. Function dengan void

`void` digunakan untuk mendeklarasikan fungsi yang tidak mengembalikan nilai (*return value*).

Contoh:

```cpp
module Main
use Console::Orion
use Console::String

func sapaSiswa(str nama) -> void {
    Console::println("Selamat siang, " + nama + "!");
}

entry main() {
    sapaSiswa("Raka");
}
```

---

## 6. Constructed dan Lambda Expression

### 6.1. Contoh penggunaan constructed

Berikut contoh penggunaan array dan lambda expression:

```cpp
module Main
use Console::String
use Console::Orion

entry main() {
    let namaSiswa[5] = str{
        "Algani", "Rifki", "Firly", "Bayu", "Ambara"
    };

    let daftarSiswa = (inputUser) {
        if (inputUser == "siswa") {
            for (int i = 0; i < 5; i++) {
                Console::println(namaSiswa[i]);
            }
        }
    }
}
```

**Catatan perubahan sintaks (26/10/2026):**

Sebelumnya, Orion menggunakan operator `->` sebelum blok kode `{...}` pada beberapa ekspresi, seperti:

- Lambda / Closure.
- `if`.
- `for`.

Contoh sintaks lama:

```cpp
let daftarSiswa = (inputUser) -> {
    // ...
};
```

Operator tersebut digunakan untuk memperjelas bahwa suatu ekspresi akan membuka blok eksekusi (*scope* baru).

Namun, aturan tersebut kini telah dihilangkan. Penggunaan `->` tidak lagi diwajibkan pada ekspresi tersebut, kecuali untuk deklarasi tertentu seperti `void`, `class`, dan lainnya.

---

## 7. Array

Orion menggunakan deklarasi array yang eksplisit dan jelas.

Contoh:

```cpp
module Main
use Console::Orion
use Console::String

entry main() {
    let namaSiswa[5] = str{
        "Algan", "Rifki", "Ahmad", "Saeful", "Ashrul"
    };

    let umurSiswa[5] = int{
        16, 18, 17, 18, 16
    };

    let daftarSiswa = (inputUser) {
        if (inputUser == "siswa") {
            for (int i = 0; i < 5; i++) {
                Console::println(namaSiswa[i]);
            }
        } else if (inputUser == "umur") {
            for (int i = 0; i < 5; i++) {
                Console::println(
                    "Umur siswa ke-" + i + " : " + umurSiswa[i]
                );
            }
        }
    }
}
```

**Catatan:**

Deklarasi array Orion menggunakan pendekatan yang eksplisit, misalnya:

```cpp
let namaSiswa[5] = str{...};
```

Dengan demikian, ukuran array dan tipe datanya dapat terlihat secara langsung.

---

## 8. Struct

### 8.1. Deklarasi dan penggunaan struct

Berikut contoh penggunaan `struct` dalam Orion:

```cpp
module Main
use Console::Orion
use Console::String

func Siswa -> struct {
    str nama;
    int umur;
    float nilai;
};

entry main() {
    let s1 = Siswa{"Raka", 17, 98.5};

    Console::println("Nama : " + s1.nama);
    Console::println("Umur : " + s1.umur);
    Console::println("Nilai : " + s1.nilai);
}
```

**Catatan perubahan sintaks (26/10/2026):**

Deklarasi struct Orion mengalami perubahan.

Sintaks lama:

```cpp
struct Siswa {
    // ...
};
```

Sintaks baru:

```cpp
func Siswa -> struct {
    // ...
};
```

Perubahan ini menjadikan deklarasi struct menggunakan pendekatan `func` dengan penanda `-> struct`.

Setiap deklarasi struct wajib diakhiri dengan semicolon (`;`) setelah kurung kurawal penutup.

### 8.2. Struct dalam array dan parameter fungsi

Contoh penggunaan struct sebagai elemen array sekaligus parameter fungsi:

```cpp
module Main
use Console::Orion

func Pelajar -> struct {
    str nama;
    int kelas;
};

func cetakInfo(Pelajar p) -> void {
    Console::println(
        "Siswa : " + p.nama + " | Kelas " + p.kelas
    );
};

entry main() {
    let daftar[2] = Pelajar{
        Pelajar{"Algani", 11},
        Pelajar{"Firly", 11}
    };

    cetakInfo(daftar[0]);
}
```

**Catatan perubahan sintaks (05/10/2026):**

Orion kini menggunakan operator `+` untuk memperjelas proses penggabungan nilai dalam ekspresi, termasuk ketika mencetak informasi menggunakan `Console::println`.

---

## 9. Input dan Output (I/O)

Pada versi sebelumnya, Orion mendukung dua variasi penggunaan input:

1. Basic Read.
2. Prompt Read.

### 9.1. Contoh penggunaan input

```cpp
module Main
use Console::Orion

entry main() {
    // Basic Read
    Console::println("Masukkan nama Anda:");
    let nama = Console::read();

    // Prompt Read
    let kota = Console::read("Masukkan kota asal: ");

    Console::println("Halo " + nama + " dari " + kota + "!");
}
```

### 9.2. Konversi tipe data

`Console::read()` mengembalikan nilai bertipe `str`.

Oleh karena itu, Orion menyediakan fungsi konversi eksplisit seperti:

- `to_int()`
- `to_float()`
- `to_str()`

Contoh:

```cpp
let inputTeks = Console::read("Masukkan umur: ");

let umur = to_int(inputTeks);
let tinggi = to_float("170.5");
let teksUmur = to_str(umur);
```

### 9.3. Contoh program kalkulator umur sederhana

```cpp
module Main
use Console::Orion
use Console::String

entry main() {
    Console::println("=== Program cek kelayakan SIM ===");

    let nama = Console::read("Masukkan nama: ");
    let inputUmur = Console::read("Masukkan umur Anda: ");

    let umur = to_int(inputUmur);

    if (umur >= 17) {
        Console::println(
            "Selamat " + nama + ", Anda sudah berhak memiliki SIM"
        );
    } else {
        let sisaTahun = 17 - umur;

        Console::println(
            "Maaf " + nama + ", Anda harus menunggu "
            + sisaTahun + " tahun lagi."
        );
    }
}
```

> **Catatan historis:** Gaya sintaks input di atas sudah tidak digunakan dan telah digantikan pada Orion: Briar v2.0.0 tanggal 26/10/2026. Contoh tersebut merupakan dokumentasi sintaks versi sebelumnya.

---

## 10. Memory Management dan Scope

### 10.1. Lexical Block Scope (`{...}`)

Orion menggunakan konsep *Lexical Scoping* dalam pengaturan memori dan cakupan variabel.

Variabel yang dideklarasikan di dalam blok `{...}` hanya berlaku selama blok tersebut aktif.

Ketika eksekusi keluar dari blok melalui `}`, memori lokal variabel tersebut akan otomatis dibersihkan (*deallocated*) dari stack.

**Contoh penggunaan yang benar:**

```cpp
entry main() {
    let x = 10;

    if (x > 5) {
        let y = 20;

        Console::println(x + y);
    }
}
```

Pada contoh di atas:
- Variabel `x` dideklarasikan di dalam `main()`.
- Variabel `y` hanya tersedia di dalam blok `if`.
- Setelah eksekusi keluar dari blok `if`, variabel `y` tidak lagi berada dalam cakupan tersebut.

### 10.2. Parameter Passing

Pembuatan variabel dan pengiriman argumen fungsi di Orion menggunakan pendekatan *pass-by-value*.

Namun, untuk struct atau array berukuran besar, maupun ketika suatu fungsi perlu mengubah data asli dari variabel yang dikirimkan, Orion menyediakan keyword `ref`.

Contoh:

```cpp
module Main
use Console::Orion

func Player -> struct {
    str name;
    int hp;
};

func healPlayer(ref Player p, int amount) -> void {
    p.hp = p.hp + amount;

    Console::println(
        p.nama + " memulihkan " + amount + " HP"
    );
};

entry main() {
    let p1 = Player{"Raka", 50};

    healPlayer(p1, 30);

    Console::println("HP Sekarang: " + p1.hp);
};
```

Keyword `ref` digunakan untuk mengirimkan referensi terhadap variabel asli sehingga perubahan di dalam fungsi dapat memengaruhi data tersebut.

---

## 11. Constants

Orion menyediakan keyword `const` untuk mendeklarasikan konstanta.

Contoh:

```cpp
let skor = 100;
skor = 150;

const PI = 3.14159;
```

`const` digunakan untuk mendeklarasikan nilai yang bersifat konstan dan tidak dimaksudkan untuk diubah setelah deklarasi.

---

## 12. Loop Control Flow

Orion menyediakan dua keyword untuk mengontrol jalannya perulangan:

| Keyword | Fungsi |
|---|---|
| `break` | Menghentikan perulangan secara paksa dan keluar dari blok loop. |
| `continue` | Melewati sisa instruksi pada iterasi saat ini dan langsung melanjutkan ke iterasi berikutnya. |

**Contoh penggunaan:**

```cpp
for (int i = 0; i < 10; i++) {
    if (i == 3) {
        continue;
    }

    if (i == 7) {
        break;
    }

    Console::println("Angka: " + i);
}
```

---

# 13. Updates dan Language Evolution

Bagian ini mendokumentasikan perkembangan sintaks dan fitur Orion berdasarkan milestone pengembangannya.

## 13.1. Update: String, Void, Function, dan Class

Berikut contoh penggunaan berbagai komponen bahasa Orion, termasuk function, void, dan class.

```cpp
module Main
use Console::Orion
use Console::String

// Function
func greet(name: str) -> str {
    return "Salve, " + name;
};

// Void
func sapaSiswa(str nama) -> void {
    Console::println("Selamat siang, " + nama + "!");
};

// Public Class
func Siswa() -> class {
    public:
        str nama;
        int umur;
        char kelas;

        func intro() -> void {
            Console::println(
                "Nama: " + nama
                + ", umur: " + umur
                + ", kelas: " + kelas
            );
        }
};

entry main() {
    let msg = greet("Cosmos");
    Console::println(msg);

    openClass::Siswa as siswa1;

    siswa1.nama = "Fitra";
    siswa1.umur = 17;
    siswa1.kelas = 'A';

    siswa1.intro();
}

// Private Class
func Siswa() -> class {
    private:
        str nama;
        int umur;
        char kelas;
}
```

### Catatan aturan Class

1. Setiap akhiran sintaks wajib menggunakan semicolon (`;`), terutama pada deklarasi `func`.
2. Semicolon setelah kurung kurawal berlaku untuk setiap jenis function, termasuk function-string, function-void, dan function-class.
3. `openClass::{namaClass}` merupakan perintah untuk memanggil atau membawa class ke dalam `entry main()`.
4. Pada function-string, tidak terdapat perubahan besar selain penambahan semicolon di bagian akhir.

---

## 13.2. Update: Penyempurnaan Sintaks

Berikut contoh sintaks Orion yang telah disempurnakan:

```cpp
module Main
use Console::Orion
use Console::String

entry main() {
    const let userBener = "admin";
    const let passBener = "kode123";

    let inputUser;
    let inputPass;

    Console::println("Masukkan username: ", Console::cin inputUser);
    Console::println("Masukkan kata sandi: ", Console::cin inputPass);

    if (inputUser == userBener && inputPass == passBener) {
        Console::println("Selamat, Anda berhasil masuk.");
    } else {
        Console::println("Maaf, Anda ditolak.");
    }
}
```

---

## 13.3. Update: Dukungan Field `str` dan `char`

**Tanggal:** 24/10/2026

Update ini melanjutkan milestone class sebelumnya yang hanya mendukung field bertipe `int`.

### Fitur yang ditambahkan

- Deklarasi field class dengan tipe `int`, `str`, dan `char`.
- Assignment string, misalnya `profil1.nama = "OrionOS";`.
- Assignment karakter, misalnya `profil1.inisial = 'O';`.
- Membaca kembali ketiga tipe field, misalnya `profil1.nama`, `profil1.umur`, dan `profil1.inisial`.
- `Console::println(...)` memilih format cetak berdasarkan tipe nilai:
  - `%s` untuk string.
  - `%d` untuk integer.
  - `%c` untuk karakter.
- Literal karakter mendukung escape sequence dasar:
  - `\n`
  - `\t`
  - `\r`
  - `\\`
  - `\'`
  - `\0`
- String literal mendukung escape sequence dasar:
  - `\n`
  - `\t`
  - `\r`
  - `\\`
  - `\"`
- Compiler memeriksa kesesuaian tipe ketika nilai di-assign ke field class.

---

## 13.4. Update: Sintaks Input dan Output (I/O) Baru

**Sintaks terbaru**

**Tanggal:** 26/10/2026  
**Versi:** Orion: Briar v2.0.0

Berikut merupakan sintaks input dan output yang digunakan pada Orion: Briar v2.0.0.

```cpp
module Main
use Console::Orion
use Console::String
use Console::IO

func Siswa() -> class {
    str nama;
    int umur;
    char kelas;

    func intro() -> void {
        Console::println(
            "Halo, nama saya " + nama
        );
    }
};

entry main() {
    const let userBenar = "admin";
    const let passBenar = "kode123";

    let inputUser = ?("Masukkan username Anda: ");
    let inputPass = ?("Masukkan password Anda: ");

    if (inputUser == userBenar && inputPass == passBenar) {
        Console::println("Anda diterima");

        openClass::Siswa as siswa1 -> io {
            nama: ?("Masukkan nama siswa: ");
            umur: ?("Masukkan umur siswa: ");
            kelas: ?("Masukkan kelas siswa: ");
        };

        Console::println("=== Biodata Siswa ===");

        siswa1.intro();
    } else {
        Console::println("Maaf, Anda ditolak.");
    }
}
```

---

# 14. Changelog Summary

Berikut rangkuman perkembangan Orion berdasarkan tanggal update yang tercantum dalam dokumentasi.

| Tanggal | Perubahan |
|---|---|
| 05/10/2026 | Penggunaan operator `+` untuk memperjelas penggabungan nilai. |
| 24/10/2026 | Dukungan field `str` dan `char` pada class. |
| 26/10/2026 | Perubahan deklarasi struct, penghapusan penggunaan `->` pada beberapa ekspresi, dan pembaruan sintaks I/O. |
| 26/10/2026 | Rilis dokumentasi Orion: Briar v2.0.0. |

---

---
# OrionCLI
*OrionCLI* saat ini masih dalam tahap pengembangan, dan akan ada update lainnya pada waktu mendatang. Progress OrionCLI saat ini baru selesai pada Stage 3.

## Perintah yang didukung saat ini

*OrionCLI* baru mendukung beberapa perintah dasar seperti:
- `./build/orion-cli.exe` + `-h`, `-v`, `--help`, `--version`, `-c`

anda mungkin masih memerlukan command ini di MINGW64 untuk menghubungkan Compiler Orion dengan OrionCLI:
`export ORION_COMPILER="Orion/Compiler/orion.exe`

---

---

# Catatan developer

Disarankan untuk menggunakan lingkungan *MSYS2 MINGW-W64* bagi user Windows.

---

*End of Orion Studio Documentation*
