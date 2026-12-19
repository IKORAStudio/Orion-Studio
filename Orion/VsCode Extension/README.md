# Orion Language Support for VS Code

Extension awal untuk bahasa pemrograman Orion berdasarkan README spesifikasi Orion yang diberikan.

## Fitur

- Mengenali file `.orion`.
- Syntax highlighting untuk keyword, tipe data, string, angka, komentar, operator, dan API `Console::...`.
- Auto-closing dan auto-surrounding untuk `{}`, `[]`, `()`, `""`, dan `''`.
- Auto-indent dasar berdasarkan `{` dan `}`.
- Format Document untuk merapikan indentasi dan menghapus spasi di awal/akhir baris.
- Pengaturan ukuran indentasi dan final newline.

## Catatan formatter

Formatter ini sengaja ringan dan berbasis kurung kurawal, bukan parser resmi Orion. Ia tidak mengubah operator atau menyisipkan/menghapus semicolon karena aturan sintaks final harus dijaga. Uji pada kode sendiri sebelum digunakan pada project penting. Baris komentar/string yang memuat kurung kurawal diabaikan saat menghitung scope.

## Pengembangan

Persyaratan: Node.js dan VS Code.

```bash
npm install
npm run compile
```

Buka folder project ini di VS Code, lalu tekan `F5` untuk membuka Extension Development Host. Buat atau buka file `sample.orion` di jendela baru itu.

Untuk menjalankan formatter:
- Klik kanan editor → **Format Document**, atau
- Jalankan `Orion: Format Document` dari Command Palette (`Ctrl+Shift+P`).

Jika VS Code meminta formatter untuk bahasa Orion, pilih **Orion Language Support** jika ada.

## Pengaturan

```json
{
  "[orion]": {
    "editor.insertSpaces": true,
    "editor.tabSize": 4,
    "editor.autoIndent": "full"
  },
  "orion.format.indentSize": 4,
  "orion.format.insertFinalNewline": true
}
```

`editor.tabSize` mengatur indentasi saat mengetik. `orion.format.indentSize` mengatur indentasi ketika menjalankan formatter.

## Contoh Orion

```orion
module Main
use Console::Orion
use Console::String

func greet(name: str) -> str {
    return "Salve, " + name;
};

entry main() {
    let msg = greet("Cosmos");
    Console::println(msg);
}
```
