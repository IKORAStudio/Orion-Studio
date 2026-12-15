#!/usr/bin/env python3
# Generator test diagnostik. Lokasi yang diharapkan dihitung dari posisi teks sumber (needle),
# BUKAN dari output compiler. Kolom dihitung dalam code point Unicode (tab = 1 kolom), 1-based.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "diag")
os.makedirs(OUT, exist_ok=True)
H = "module Main\nuse Console::Orion\n"
HIO = H + "use Console::IO\n"

def locate(data, needle, nth=1, delta=0):
    idx = -1
    for _ in range(nth):
        idx = data.index(needle, idx + 1)
    prefix = data[:idx]
    line = prefix.count(b"\n") + 1
    col = len(prefix[prefix.rfind(b"\n") + 1:].decode("utf-8")) + 1 + delta
    return line, col

CASES = []
def case(name, src, desc, needle, cls=None, nth=1, delta=0, io=False, loc=True):
    head = HIO if io else H
    data = (head + src) if isinstance(src, str) else (head.encode() + src)
    if isinstance(data, str): data = data.encode("utf-8")
    nd = needle.encode("utf-8") if isinstance(needle, str) else needle
    CASES.append((name, data, desc, nd, cls, nth, delta, loc))

PROFIL = '''func Profil() -> class {
public:
    str nama = "x";
    int umur = 1;
    func intro() -> void {
        Console::println(nama);
    };
};
'''

# ------------------------- lexer
case("lex_char_two", "entry main() {\n    let c = 'AB';\n}\n",
     "Character literal harus tepat satu karakter dan ditutup dengan '\\''", "B'")
case("lex_char_empty", "entry main() {\n    let c = '';\n}\n", "Character literal kosong", "''")
case("lex_string_newline", "entry main() {\n    let s = \"abc;\n}\n",
     "String literal tidak boleh berganti baris (kutip penutup tidak ditemukan)", "\"abc")
case("lex_string_eof", "entry main() {\n    let s = \"abc", "String literal tidak ditutup dengan '\"'", "\"abc")
case("lex_escape_unknown", "entry main() {\n    let s = \"ab\\qcd\";\n}\n", "Escape sequence '\\q' tidak dikenali", "\\q")
case("lex_escape_in_char", "entry main() {\n    let c = '\\\"';\n}\n", "Escape sequence '\\\"' tidak dikenali", "\\\"")
case("lex_utf8_string", b"entry main() {\n    let s = \"\xc3\xa9\xe2\x82\xac\xff\";\n}\n",
     "String literal mengandung byte UTF-8 tidak valid", b"\xff")
case("lex_utf8_char", b"entry main() {\n    let c = '\xff';\n}\n",
     "Character literal mengandung byte UTF-8 tidak valid", b"\xff")
case("lex_number_huge", "entry main() {\n    let x = " + "9" * 400 + ";\n}\n", "Literal angka terlalu besar", "9" * 5)

# ------------------------- parser
case("parse_missing_semicolon", "entry main() {\n    let x = 5\n    let y = 6;\n}\n",
     "Diharapkan ';' setelah Deklarasi variabel", "5\n", delta=1)
case("parse_missing_semicolon_field", "func Profil() -> class {\npublic:\n    int umur\n    str nama;\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Diharapkan ';' setelah deklarasi field", "umur", cls="Profil", delta=4)
case("parse_unclosed_entry", "entry main() {\n    if (1 == 1) {\n        Console::println(\"x\");\n    }\n",
     "Blok entry main '{' tidak ditutup: '}' tidak ditemukan sampai akhir file", "{\n    if")
case("parse_unclosed_if", "entry main() {\n    if (1 == 1) {\n        Console::println(\"x\");\n",
     "Blok '{' tidak ditutup: '}' tidak ditemukan sampai akhir file", "{\n        Console")
case("parse_unclosed_class", "func Profil() -> class {\npublic:\n    int umur;\n",
     "Body class 'Profil' tidak ditutup: '}' tidak ditemukan sampai akhir file", "{\npublic", cls="Profil")
case("parse_let_no_name", "entry main() {\n    let = 5;\n}\n", "Diharapkan nama variabel setelah 'let'", "= 5")
case("parse_expr_unknown_unicode", "entry main() {\n    let s = \"é€\" + ;\n}\n", "Ekspresi tidak dikenal", ";\n}")
case("parse_expr_unknown_tab", "entry main() {\n\tlet x = ;\n}\n", "Ekspresi tidak dikenal", ";\n}")
case("parse_multiline_expr", "entry main() {\n    Console::println(\n        \"Halo \" +\n        \"umur \" + ;\n    );\n}\n",
     "Ekspresi tidak dikenal", ";\n    );")
case("parse_dup_field", "func Profil() -> class {\npublic:\n    str nama;\n    int nama;\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Field 'nama' sudah dideklarasikan di class 'Profil'", "nama;", nth=2, cls="Profil")
case("parse_dup_method", "func Profil() -> class {\npublic:\n    func f() -> void {\n        Console::println(1);\n    };\n    func f() -> void {\n        Console::println(2);\n    };\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Method 'f' sudah dideklarasikan di class 'Profil'", "f()", nth=2, cls="Profil")
case("parse_method_ret_int", "func Profil() -> class {\npublic:\n    func f() -> int {\n        Console::println(1);\n    };\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Method 'f' mengembalikan 'int': saat ini hanya tipe 'void' yang didukung", "int {", cls="Profil")
case("parse_field_init_type", "func Profil() -> class {\npublic:\n    int umur = \"tujuh\";\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Nilai awal field 'umur' di class 'Profil' harus literal int", "\"tujuh\"", cls="Profil")
case("parse_io_without_use", "entry main() {\n    let a = ?(\"x\");\n}\n", "Input '?' memerlukan 'use Console::IO'", "?(")
case("parse_unknown_function", "entry main() {\n    let x = foo(1);\n}\n",
     "Fungsi 'foo' belum didukung (fungsi bawaan yang tersedia: to_int, to_str, len)", "foo")
case("parse_method_as_expr", PROFIL + "entry main() {\n    openClass::Profil as p;\n    let x = p.intro();\n}\n",
     "Method 'intro' hanya dapat dipanggil sebagai statement (method baru mendukung void)", "intro()", nth=2)
case("parse_param_dup", "func Profil() -> class {\npublic:\n    func f(int a, int a) -> void {\n        Console::println(a);\n    };\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Parameter 'a' sudah dideklarasikan di scope ini", "a)", cls="Profil")
case("parse_stmt_unknown", "entry main() {\n    foo bar;\n}\n", "Statement tidak dikenali setelah 'foo'", "foo")
case("parse_unknown_namespace", "entry main() {\n    Foo::bar(1);\n}\n", "Namespace 'Foo' tidak dikenali", "Foo")
case("parse_console_fn", "entry main() {\n    Console::print(1);\n}\n", "Fungsi 'Console::print' belum didukung", "print")

# ------------------------- semantik (codegen)
case("sem_undef_var", "entry main() {\n    Console::println(zz);\n}\n", "Variabel 'zz' belum dideklarasikan", "zz")
case("sem_undef_field_read", PROFIL + "entry main() {\n    openClass::Profil as p;\n    Console::println(p.alamat);\n}\n",
     "Field 'alamat' tidak ditemukan di class 'Profil' (objek 'p')", "alamat", cls="Profil")
case("sem_undef_field_assign", PROFIL + "entry main() {\n    openClass::Profil as p;\n    p.alamat = \"Jakarta\";\n}\n",
     "Field 'alamat' tidak ditemukan di class 'Profil' (objek 'p')", "alamat", cls="Profil")
case("sem_private_field", "func Profil() -> class {\nprivate:\n    int rahasia;\n};\nentry main() {\n    openClass::Profil as p;\n    p.rahasia = 1;\n}\n",
     "Field 'rahasia' di class 'Profil' bersifat private", "rahasia", nth=2, cls="Profil")
case("sem_field_assign_type", PROFIL + "entry main() {\n    openClass::Profil as p;\n    p.umur = \"a\" + \"b\";\n}\n",
     "Tipe nilai tidak cocok untuk field 'umur' (tipe yang diharapkan: int)", "\"a\" +", cls="Profil")
case("sem_const_reassign", "entry main() {\n    const let a = 1;\n    a = 2;\n}\n",
     "Variabel 'a' bersifat const dan tidak dapat diubah setelah inisialisasi", "a = 2")
case("sem_var_assign_type", "entry main() {\n    let x = 1;\n    x = 1 + 2 == 3;\n}\n",
     "Tipe nilai tidak cocok untuk variabel 'x' (tipe variabel: int, tipe nilai: bool)", "1 + 2 ==")
case("sem_dup_var", "entry main() {\n    let a = 1;\n    let a = 2;\n}\n",
     "Variabel 'a' sudah dideklarasikan di scope ini", "a = 2")
case("sem_op_type", "entry main() {\n    Console::println(\"a\" - 1);\n}\n",
     "Operator '-' tidak mendukung operand bertipe str dan int", "- 1")
case("sem_op_type_unicode", "entry main() {\n    let s = \"é€\" - 1;\n}\n",
     "Operator '-' tidak mendukung operand bertipe str dan int", "- 1")
case("sem_cond_type", "entry main() {\n    if (\"x\") {\n        Console::println(\"x\");\n    }\n}\n",
     "Kondisi harus bertipe bool atau int, bukan str", "\"x\")")
case("sem_method_not_found", PROFIL + "entry main() {\n    openClass::Profil as p;\n    p.halo();\n}\n",
     "Method 'halo' tidak ditemukan di class 'Profil' (objek 'p')", "halo", cls="Profil")
case("sem_method_private", "func Profil() -> class {\nprivate:\n    func rahasia() -> void {\n        Console::println(1);\n    };\n};\nentry main() {\n    openClass::Profil as p;\n    p.rahasia();\n}\n",
     "Method 'rahasia' di class 'Profil' bersifat private", "rahasia()", nth=2, cls="Profil")
case("sem_method_argcount", "func Profil() -> class {\npublic:\n    func f(int a) -> void {\n        Console::println(a);\n    };\n};\nentry main() {\n    openClass::Profil as p;\n    p.f();\n}\n",
     "Method 'f' membutuhkan 1 argumen, diberikan 0", "f();", cls="Profil")
case("sem_method_argtype", "func Profil() -> class {\npublic:\n    func f(int a) -> void {\n        Console::println(a);\n    };\n};\nentry main() {\n    openClass::Profil as p;\n    p.f(\"x\");\n}\n",
     "Argumen ke-1 method 'f' bertipe str, diharapkan int", "\"x\"", cls="Profil")
case("sem_in_method_undefined", "func Profil() -> class {\npublic:\n    int umur;\n    func f() -> void {\n        Console::println(alamat);\n    };\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Variabel 'alamat' belum dideklarasikan", "alamat", cls="Profil")
case("sem_in_method_field_type", "func Profil() -> class {\npublic:\n    int umur;\n    func f() -> void {\n        umur = \"x\";\n    };\n};\nentry main() {\n    Console::println(\"x\");\n}\n",
     "Tipe nilai tidak cocok untuk field 'umur' (tipe yang diharapkan: int)", "\"x\"", cls="Profil")
case("sem_io_unknown_field", "func Profil() -> class {\npublic:\n    str nama;\n};\nentry main() {\n    openClass::Profil as p -> io {\n        alamat = ?(\"x\");\n    };\n}\n",
     "Field 'alamat' tidak ditemukan di class 'Profil' (objek 'p')", "alamat", cls="Profil", io=True)
case("sem_io_type", "func Profil() -> class {\npublic:\n    int umur;\n};\nentry main() {\n    openClass::Profil as p -> io {\n        umur = \"abc\";\n    };\n}\n",
     "Tipe nilai tidak cocok untuk field 'umur' (tipe yang diharapkan: int)", "\"abc\"", cls="Profil", io=True)
case("sem_typed_mismatch", "entry main() {\n    int x = \"a\";\n}\n",
     "Tipe nilai awal variabel 'x' tidak cocok (dideklarasikan int, nilai bertipe str)", "\"a\"")
case("sem_int_range", "entry main() {\n    let x = 99999999999;\n}\n",
     "Literal int di luar jangkauan 32-bit (maksimum 2147483647)", "99999999999")
case("sem_float_literal", "entry main() {\n    let f = 1.5;\n}\n", "Tipe float belum didukung (literal desimal ditolak)", "1.5")
case("sem_len_type", "entry main() {\n    Console::println(len(5));\n}\n", "Fungsi 'len' hanya untuk str, bukan int", "5)")
case("sem_class_not_found", "entry main() {\n    openClass::Nope as n;\n}\n", "Class 'Nope' tidak ditemukan", "Nope", cls="Nope")
case("sem_dup_object", PROFIL + "entry main() {\n    openClass::Profil as p;\n    openClass::Profil as p;\n}\n",
     "Objek 'p' sudah dideklarasikan di scope ini", "p;", nth=2)
case("sem_object_vs_var", PROFIL + "entry main() {\n    let p = 1;\n    openClass::Profil as p;\n}\n",
     "Nama 'p' sudah dipakai oleh variabel di scope ini", "p;")
case("sem_prompt_type", "entry main() {\n    let a = ?(5);\n}\n", "Prompt input harus bertipe str, bukan int", "5)", io=True)
case("sem_undef_object", "entry main() {\n    zz.x = 1;\n}\n", "Objek 'zz' belum dideklarasikan", "zz")
case("sem_scope_leak", "entry main() {\n    if (1 == 1) {\n        let z = 1;\n    }\n    Console::println(z);\n}\n",
     "Variabel 'z' belum dideklarasikan", "z);")
case("sem_char_op", "entry main() {\n    Console::println('a' + 1);\n}\n",
     "Operator '+' tidak mendukung operand bertipe char dan int", "+ 1")
case("sem_not_type", "entry main() {\n    if (!1) {\n        Console::println(\"x\");\n    }\n}\n",
     "Operator '!' hanya untuk bool, bukan int", "!1")

for (name, data, desc, nd, cls, nth, delta, loc) in CASES:
    line, col = locate(data, nd, nth, delta)
    with open(os.path.join(OUT, name + ".orion"), "wb") as f: f.write(data)
    exp = "Error: " + desc + "\n"
    if cls: exp += "Class: " + cls + "\n"
    exp += "Location: @FILE@:%d:%d\n" % (line, col)
    with open(os.path.join(OUT, name + ".expected_diag"), "w", encoding="utf-8", newline="") as f: f.write(exp)
print("generated", len(CASES), "diag tests")
