// Uji unit format diagnostik (tanpa LLVM). Kompilasi: clang++ -std=c++17 -I. tests/diagnostics_test.cpp
#include "Diagnostics.h"
#include <iostream>
#include <stdexcept>
using namespace Orion;
static int fails = 0;
static void check(const std::string& got, const std::string& want, int line) {
    if (got != want) { std::cout << "FAIL line " << line << "\n--- want\n" << want << "--- got\n" << got; fails++; }
}
#define CHECK(g, w) check((g), (w), __LINE__)
int main() {
    // Error + Class + Location
    CHECK(FormatDiagnostic(OrionError("Field 'alamat' tidak ditemukan", {24, 12}, "Profil"), "main.orion"),
          "Error: Field 'alamat' tidak ditemukan\nClass: Profil\nLocation: main.orion:24:12\n");
    // Tanpa class -> tidak ada baris Class
    CHECK(FormatDiagnostic(OrionError("Variabel 'x' belum dideklarasikan", {3, 5}), "a/b.orion"),
          "Error: Variabel 'x' belum dideklarasikan\nLocation: a/b.orion:3:5\n");
    // Lokasi tidak diketahui -> tidak ada baris Location (tidak mengarang)
    CHECK(FormatDiagnostic(OrionError("Gagal internal"), "x.orion"), "Error: Gagal internal\n");
    CHECK(FormatDiagnostic(OrionError("Gagal di class", {}, "Profil"), "x.orion"), "Error: Gagal di class\nClass: Profil\n");
    // Baris diketahui tetapi kolom tidak -> hanya baris, kolom tidak dikarang
    CHECK(FormatDiagnostic(OrionError("Hanya baris", {7, 0}), "x.orion"), "Error: Hanya baris\nLocation: x.orion:7\n");
    // Kolom tanpa baris -> lokasi dianggap tidak diketahui
    CHECK(FormatDiagnostic(OrionError("Kolom saja", {0, 9}), "x.orion"), "Error: Kolom saja\n");
    // Exception non-Orion: tanpa Class dan tanpa Location
    CHECK(FormatDiagnostic(std::runtime_error("kegagalan lain"), "x.orion"), "Error: kegagalan lain\n");
    // OrionError lewat referensi std::exception tetap diformat penuh
    try { throw OrionError("lewat base", {1, 2}, "K"); }
    catch (const std::exception& e) { CHECK(FormatDiagnostic(e, "f.orion"), "Error: lewat base\nClass: K\nLocation: f.orion:1:2\n"); }
    std::cout << (fails ? "DIAGNOSTICS TEST FAILED\n" : "DIAGNOSTICS TEST OK\n");
    return fails != 0;
}
