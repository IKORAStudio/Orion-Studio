#include "CodeGen.h"
#include "Parser.h"
#include "Runtime.h"
#include "Diagnostics.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib> // std::system
#include <llvm/Support/raw_ostream.h>

int main(int argc, char* argv[]) {
    // 1. Cek apakah pengguna memasukkan nama file .orion
    if (argc < 2) {
        std::cout << "Penggunaan: ./orion.exe \n";
        std::cout << "Contoh    : ./orion.exe test.orion\n";
        return 1;
    }

    std::string filePath = argv[1];

    // 2. Baca isi file .orion
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << Orion::FormatDiagnostic(Orion::OrionError("Tidak dapat membuka file '" + filePath + "'"), filePath);
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string sourceCode = buffer.str();
    file.close();

    std::cout << "Membaca file: " << filePath << "...\n";

    try {
        // 3. Inisialisasi Compiler State
        Orion::InitializeOrionCompiler("MainModule");

        // 4. Parse file .orion menjadi AST Node
        Orion::Parser parser(sourceCode);
        auto programAST = parser.parseProgram();

        // 5. Generate LLVM IR
        programAST->codegen();

        // 6. Simpan LLVM IR ke file output.ll
        std::error_code ec;
        llvm::raw_fd_ostream irFile("output.ll", ec);
        if (ec) {
            std::cerr << Orion::FormatDiagnostic(Orion::OrionError("Gagal menyimpan output.ll: " + ec.message()), filePath);
            return 1;
        }
        Orion::TheModule->print(irFile, nullptr);
        irFile.close();

        std::cout << "[✓] LLVM IR berhasil dibuat: output.ll\n";

        // 7. Kompilasi LLVM IR menjadi executable native dengan Clang
        std::cout << "Membangun native executable (output.exe)...\n";
        // Runtime C kecil (UTF-8, panjang string) ditulis ke orion_runtime.c lalu di-link.
        {
            std::ofstream rt("orion_runtime.c");
            rt << Orion::RuntimeSource;
        }
        int buildResult = std::system("clang output.ll orion_runtime.c -o output.exe");

        if (buildResult == 0) {
            std::cout << "[✓] SUKSES! File 'output.exe' berhasil dibuat!\n";
        } else {
            std::cerr << Orion::FormatDiagnostic(Orion::OrionError("Gagal mengompilasi output.ll ke output.exe (clang)"), filePath);
            return 1;
        }

    } catch (const std::exception& e) {
        // Format tiga baris: Error / Class (jika relevan) / Location (jika diketahui).
        std::cerr << Orion::FormatDiagnostic(e, filePath);
        return 1;
    }

    return 0;
}