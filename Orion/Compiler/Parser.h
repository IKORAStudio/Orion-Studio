#ifndef ORION_PARSER_H
#define ORION_PARSER_H

#include "CodeGen.h"
#include "Diagnostics.h"
#include <string>
#include <vector>
#include <memory>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace Orion {

// ============================================================================
// 1. TOKEN TYPES (Lexer)
// Karakter tunggal (; , . = + - * / ( ) { } :) dikembalikan sebagai nilai char-nya.
// ============================================================================
enum Token {
    TOK_EOF        = -1,
    TOK_MODULE     = -2,
    TOK_USE        = -3,
    TOK_ENTRY      = -4,
    TOK_LET        = -5,
    TOK_IDENTIFIER = -6,
    TOK_NUMBER     = -7,
    TOK_STRING     = -8,
    TOK_CHAR       = -9,
    TOK_ARROW      = -10, // ->
    TOK_SCOPE      = -11, // ::
    TOK_FUNC       = -12,
    TOK_CLASS      = -13,
    TOK_OPENCLASS  = -14,
    TOK_AS         = -15,
    TOK_PUBLIC     = -16,
    TOK_PRIVATE    = -17,
    TOK_CONST      = -18,
    TOK_IF         = -19,
    TOK_ELSE       = -20,
    TOK_EQ         = -21, // ==
    TOK_NEQ        = -22, // !=
    TOK_LE         = -23, // <=
    TOK_GE         = -24, // >=
    TOK_AND        = -25, // &&
    TOK_OR         = -26  // ||
};

// ============================================================================
// 2. LEXER (Tokenizer)
// ============================================================================
class Lexer {
    std::string Source;
    size_t Index = 0;
    int CurLine = 1;
    size_t LineStart = 0; // indeks byte awal baris saat ini (untuk menghitung kolom)

    char peekChar(size_t offset = 0) const {
        return (Index + offset < Source.length()) ? Source[Index + offset] : '\0';
    }

    char nextChar() {
        char c = Source[Index++];
        if (c == '\n') { CurLine++; LineStart = Index; }
        return c;
    }

    // Kolom (1-based, dalam code point Unicode) untuk posisi byte idx pada baris saat ini.
    int colAt(size_t idx) const {
        int col = 1;
        for (size_t i = LineStart; i < idx && i < Source.length(); i++)
            if (((unsigned char)Source[i] & 0xC0) != 0x80) col++;
        return col;
    }

    [[noreturn]] void lexErrorAt(SourceLoc where, const std::string& msg) const {
        throw OrionError(msg, where);
    }
    [[noreturn]] void lexError(const std::string& msg) const { // di posisi pembacaan saat ini
        lexErrorAt({CurLine, colAt(Index)}, msg);
    }

    // Decode satu karakter UTF-8 di Source[pos]. Menolak byte lanjutan tanpa lead, urutan terpotong,
    // overlong, surrogate, dan nilai > U+10FFFF.
    static bool decodeUtf8(const std::string& s, size_t pos, uint32_t& cp, int& len) {
        unsigned char c = (unsigned char)s[pos];
        uint32_t min;
        int need;
        if (c < 0x80) { cp = c; len = 1; return true; }
        if (c >= 0xC2 && c <= 0xDF)      { need = 1; cp = c & 0x1F; min = 0x80; }
        else if (c >= 0xE0 && c <= 0xEF) { need = 2; cp = c & 0x0F; min = 0x800; }
        else if (c >= 0xF0 && c <= 0xF4) { need = 3; cp = c & 0x07; min = 0x10000; }
        else return false;
        if (pos + need >= s.length()) return false; // urutan terpotong
        for (int i = 1; i <= need; i++) {
            unsigned char cc = (unsigned char)s[pos + i];
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
        len = need + 1;
        return true;
    }

    // Membaca karakter setelah '\' dan mengembalikan nilai escape-nya.
    char readEscape(bool inChar) {
        SourceLoc at{CurLine, colAt(Index - 1)}; // lokasi '\' pembuka escape
        if (Index >= Source.length()) lexErrorAt(at, "Escape sequence tidak lengkap");
        char e = nextChar();
        switch (e) {
            case 'n':  return '\n';
            case 't':  return '\t';
            case 'r':  return '\r';
            case '\\': return '\\';
            case '0':  if (inChar) return '\0'; break;
            case '\'': if (inChar) return '\''; break;
            case '"':  if (!inChar) return '"'; break;
        }
        lexErrorAt(at, std::string("Escape sequence '\\") + (e == '\n' ? std::string("<baris baru>") : std::string(1, e)) +
                       "' tidak dikenali");
    }

public:
    std::string IdentifierStr;
    std::string StringVal;
    uint32_t CharVal = 0; // code point Unicode dari literal char
    double NumVal = 0;
    bool NumIsFloat = false;
    int TokLine = 1; // baris awal token terakhir yang dibaca
    int TokCol = 1;  // kolom awal token terakhir yang dibaca
    int EndLine = 1; // posisi tepat setelah token terakhir (untuk error "diharapkan ';'")
    int EndCol = 1;

    Lexer(std::string src) : Source(std::move(src)) {}

    int gettok() {
        int t = lexToken();
        EndLine = CurLine;
        EndCol = colAt(Index);
        return t;
    }

private:
    int lexToken() {
        // Lewati spasi dan komentar '//'
        while (Index < Source.length()) {
            if (isspace((unsigned char)peekChar())) {
                nextChar();
            } else if (peekChar() == '/' && peekChar(1) == '/') {
                while (Index < Source.length() && peekChar() != '\n') Index++;
            } else {
                break;
            }
        }

        TokLine = CurLine;
        TokCol = colAt(Index);
        const SourceLoc tokStart{TokLine, TokCol};
        if (Index >= Source.length()) return TOK_EOF;

        char LastChar = nextChar();

        // Operator panah ->
        if (LastChar == '-' && peekChar() == '>') {
            Index++;
            return TOK_ARROW;
        }

        // Scope resolution ::
        if (LastChar == ':' && peekChar() == ':') {
            Index++;
            return TOK_SCOPE;
        }

        // Operator dua karakter: == != <= >= && ||
        if (LastChar == '=' && peekChar() == '=') { Index++; return TOK_EQ; }
        if (LastChar == '!' && peekChar() == '=') { Index++; return TOK_NEQ; }
        if (LastChar == '<' && peekChar() == '=') { Index++; return TOK_LE; }
        if (LastChar == '>' && peekChar() == '=') { Index++; return TOK_GE; }
        if (LastChar == '&' && peekChar() == '&') { Index++; return TOK_AND; }
        if (LastChar == '|' && peekChar() == '|') { Index++; return TOK_OR; }

        // Identifier / keyword
        if (isalpha((unsigned char)LastChar) || LastChar == '_') {
            IdentifierStr = LastChar;
            while (isalnum((unsigned char)peekChar()) || peekChar() == '_') {
                IdentifierStr += nextChar();
            }

            if (IdentifierStr == "module")    return TOK_MODULE;
            if (IdentifierStr == "use")       return TOK_USE;
            if (IdentifierStr == "entry")     return TOK_ENTRY;
            if (IdentifierStr == "let")       return TOK_LET;
            if (IdentifierStr == "func")      return TOK_FUNC;
            if (IdentifierStr == "class")     return TOK_CLASS;
            if (IdentifierStr == "openClass") return TOK_OPENCLASS;
            if (IdentifierStr == "as")        return TOK_AS;
            if (IdentifierStr == "public")    return TOK_PUBLIC;
            if (IdentifierStr == "private")   return TOK_PRIVATE;
            if (IdentifierStr == "const")     return TOK_CONST;
            if (IdentifierStr == "if")        return TOK_IF;
            if (IdentifierStr == "else")      return TOK_ELSE;
            return TOK_IDENTIFIER;
        }

        // String literal "...": error menunjuk ke kutip pembuka atau ke byte yang salah
        if (LastChar == '"') {
            StringVal.clear();
            while (true) {
                if (Index >= Source.length()) lexErrorAt(tokStart, "String literal tidak ditutup dengan '\"'");
                unsigned char c = (unsigned char)peekChar();
                if (c == '"') { nextChar(); break; }
                if (c == '\n') lexErrorAt(tokStart, "String literal tidak boleh berganti baris (kutip penutup tidak ditemukan)");
                if (c == '\\') {
                    nextChar();
                    StringVal += readEscape(false);
                } else if (c >= 0x80) {
                    uint32_t cp; int len;
                    if (!decodeUtf8(Source, Index, cp, len))
                        lexError("String literal mengandung byte UTF-8 tidak valid");
                    StringVal.append(Source, Index, len);
                    Index += len;
                } else {
                    StringVal += nextChar();
                }
            }
            return TOK_STRING;
        }

        // Character literal 'x': tepat satu karakter Unicode (escape dasar atau satu code point UTF-8)
        if (LastChar == '\'') {
            if (Index >= Source.length()) lexErrorAt(tokStart, "Character literal tidak lengkap");
            unsigned char c = (unsigned char)peekChar();
            if (c == '\'') lexErrorAt(tokStart, "Character literal kosong");
            if (c == '\n') lexErrorAt(tokStart, "Character literal tidak boleh berganti baris");
            uint32_t cp;
            if (c == '\\') {
                nextChar();
                cp = (unsigned char)readEscape(true);
            } else if (c < 0x80) {
                cp = c;
                nextChar();
            } else {
                int len;
                if (!decodeUtf8(Source, Index, cp, len))
                    lexError("Character literal mengandung byte UTF-8 tidak valid");
                Index += len;
            }
            if (peekChar() != '\'')
                lexError("Character literal harus tepat satu karakter dan ditutup dengan '\\''");
            Index++;
            CharVal = cp;
            return TOK_CHAR;
        }

        // Angka (int / float)
        if (isdigit((unsigned char)LastChar)) {
            std::string NumStr(1, LastChar);
            NumIsFloat = false;
            while (isdigit((unsigned char)peekChar())) NumStr += nextChar();
            if (peekChar() == '.' && isdigit((unsigned char)peekChar(1))) {
                NumIsFloat = true;
                NumStr += nextChar();
                while (isdigit((unsigned char)peekChar())) NumStr += nextChar();
            }
            try {
                NumVal = std::stod(NumStr);
            } catch (const std::exception&) {
                lexErrorAt(tokStart, "Literal angka terlalu besar");
            }
            return TOK_NUMBER;
        }

        return (unsigned char)LastChar;
    }
};

// ============================================================================
// 3. PARSER
// ============================================================================
class Parser {
    Lexer lexer;
    int CurTok = 0;
    bool usesIO = false;       // true jika ada `use Console::IO` (syarat memakai `?` dan blok `-> io`)
    std::string currentClass;  // class yang sedang di-parse (untuk baris "Class:" pada error)
    SourceLoc prevEnd;         // posisi tepat setelah token sebelum CurTok

    int getNextToken() {
        prevEnd = {lexer.EndLine, lexer.EndCol};
        return CurTok = lexer.gettok();
    }

    // Lokasi token saat ini (CurTok).
    SourceLoc here() const { return {lexer.TokLine, lexer.TokCol}; }

    [[noreturn]] void errorAt(SourceLoc where, const std::string& msg) const {
        throw OrionError(msg, where, currentClass);
    }
    [[noreturn]] void error(const std::string& msg) const { errorAt(here(), msg); }

    // Mengisi lokasi node: loc = lokasi utama, start = awal ekspresi/pernyataan.
    template <class T>
    static std::unique_ptr<T> at(std::unique_ptr<T> node, SourceLoc loc, SourceLoc start) {
        node->loc = loc;
        node->start = start;
        return node;
    }
    template <class T>
    static std::unique_ptr<T> at(std::unique_ptr<T> node, SourceLoc loc) { return at(std::move(node), loc, loc); }

    void requireIO(const char* what) {
        if (!usesIO) error(std::string(what) + " memerlukan 'use Console::IO'");
    }

    void expectToken(int tok, const std::string& msg) {
        if (CurTok != tok) error(msg);
        getNextToken();
    }

    std::string expectIdentifier(const char* msg) {
        if (CurTok != TOK_IDENTIFIER) error(msg);
        std::string name = lexer.IdentifierStr;
        getNextToken();
        return name;
    }

    // ';' yang hilang dilaporkan tepat setelah token terakhir pernyataan (tempat ';' seharusnya).
    void consumeSemicolon(const char* context) {
        if (CurTok != ';') errorAt(prevEnd, std::string("Diharapkan ';' setelah ") + context);
        getNextToken();
    }

    static bool isPrimitiveTypeName(const std::string& n) { return n == "int" || n == "str" || n == "char"; }

public:
    Parser(std::string source) : lexer(std::move(source)) {
        getNextToken();
    }

    // ---- Expressions ------------------------------------------------------
    std::unique_ptr<ASTNode> parsePrimary() {
        const SourceLoc loc = here();
        if (CurTok == TOK_NUMBER) {
            auto res = std::make_unique<NumberLiteralAST>(lexer.NumVal, lexer.NumIsFloat);
            getNextToken();
            return at(std::move(res), loc);
        }
        if (CurTok == TOK_STRING) {
            auto res = std::make_unique<StringLiteralAST>(lexer.StringVal);
            getNextToken();
            return at(std::move(res), loc);
        }
        if (CurTok == TOK_CHAR) {
            auto res = std::make_unique<CharacterLiteralAST>(lexer.CharVal);
            getNextToken();
            return at(std::move(res), loc);
        }
        if (CurTok == '?') { // ?("prompt") atau ?()
            requireIO("Input '?'");
            getNextToken();
            expectToken('(', "Diharapkan '(' setelah '?'");
            std::unique_ptr<ASTNode> prompt;
            if (CurTok != ')') prompt = parseExpression();
            expectToken(')', "Diharapkan ')' setelah prompt input");
            return at(std::make_unique<InputExprAST>(std::move(prompt)), loc);
        }
        if (CurTok == '!') {
            getNextToken();
            return at(std::make_unique<UnaryNotAST>(parsePrimary()), loc);
        }
        if (CurTok == TOK_IDENTIFIER) {
            std::string name = lexer.IdentifierStr;
            getNextToken();
            if (CurTok == '(') { // fungsi bawaan: to_int(x), to_str(x), len(s)
                if (name != "to_int" && name != "to_str" && name != "len")
                    errorAt(loc, "Fungsi '" + name + "' belum didukung (fungsi bawaan yang tersedia: to_int, to_str, len)");
                getNextToken();
                auto arg = parseExpression();
                expectToken(')', "Diharapkan ')' setelah argumen " + name);
                return at(std::make_unique<ConversionAST>(name, std::move(arg)), loc);
            }
            if (CurTok == '.') { // objek.field
                getNextToken();
                const SourceLoc memberLoc = here();
                std::string field = expectIdentifier("Diharapkan nama field setelah '.'");
                if (CurTok == '(')
                    errorAt(memberLoc, "Method '" + field + "' hanya dapat dipanggil sebagai statement (method baru mendukung void)");
                auto node = std::make_unique<MemberExprAST>(name, field);
                node->memberLoc = memberLoc;
                return at(std::move(node), loc);
            }
            return at(std::make_unique<VariableExprAST>(name), loc);
        }
        if (CurTok == '(') {
            getNextToken();
            auto V = parseExpression();
            expectToken(')', "Diharapkan ')' setelah ekspresi");
            return V;
        }
        if (CurTok == '-') { // unary minus
            getNextToken();
            auto operand = parsePrimary();
            auto zero = at(std::make_unique<NumberLiteralAST>(0, false), loc);
            return at(std::make_unique<BinaryExprAST>("-", std::move(zero), std::move(operand)), loc);
        }
        error("Ekspresi tidak dikenal");
    }

    // Node biner: loc = operator (untuk error operator), start = awal operand kiri.
    std::unique_ptr<ASTNode> makeBinary(const std::string& op, SourceLoc opLoc,
                                        std::unique_ptr<ASTNode> LHS, std::unique_ptr<ASTNode> RHS) {
        SourceLoc start = LHS->start;
        return at(std::make_unique<BinaryExprAST>(op, std::move(LHS), std::move(RHS)), opLoc, start);
    }

    std::unique_ptr<ASTNode> parseTerm() {
        auto LHS = parsePrimary();
        while (CurTok == '*' || CurTok == '/') {
            std::string op(1, (char)CurTok);
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parsePrimary();
            LHS = makeBinary(op, opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    // '+' dan '-' (termasuk penggabungan string; semantiknya diputuskan di codegen)
    std::unique_ptr<ASTNode> parseAdditive() {
        auto LHS = parseTerm();
        while (CurTok == '+' || CurTok == '-') {
            std::string op(1, (char)CurTok);
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parseTerm();
            LHS = makeBinary(op, opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    // Presedensi (rendah -> tinggi): || , && , == != , < > <= >= , + - , * / , unary
    std::unique_ptr<ASTNode> parseRelational() {
        auto LHS = parseAdditive();
        while (CurTok == '<' || CurTok == '>' || CurTok == TOK_LE || CurTok == TOK_GE) {
            std::string op = CurTok == TOK_LE ? "<=" : CurTok == TOK_GE ? ">=" : std::string(1, (char)CurTok);
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parseAdditive();
            LHS = makeBinary(op, opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    std::unique_ptr<ASTNode> parseEquality() {
        auto LHS = parseRelational();
        while (CurTok == TOK_EQ || CurTok == TOK_NEQ) {
            std::string op = (CurTok == TOK_EQ) ? "==" : "!=";
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parseRelational();
            LHS = makeBinary(op, opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    std::unique_ptr<ASTNode> parseLogicalAnd() {
        auto LHS = parseEquality();
        while (CurTok == TOK_AND) {
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parseEquality();
            LHS = makeBinary("&&", opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    std::unique_ptr<ASTNode> parseExpression() {
        auto LHS = parseLogicalAnd();
        while (CurTok == TOK_OR) {
            SourceLoc opLoc = here();
            getNextToken();
            auto RHS = parseLogicalAnd();
            LHS = makeBinary("||", opLoc, std::move(LHS), std::move(RHS));
        }
        return LHS;
    }

    // ---- Blok & if --------------------------------------------------------
    // Blok tanpa penutup dilaporkan di '{' pembukanya (bukan di akhir file).
    std::vector<std::unique_ptr<ASTNode>> parseBlock() {
        const SourceLoc open = here();
        expectToken('{', "Diharapkan '{' untuk membuka blok");
        std::vector<std::unique_ptr<ASTNode>> body;
        while (CurTok != '}') {
            if (CurTok == TOK_EOF) errorAt(open, "Blok '{' tidak ditutup: '}' tidak ditemukan sampai akhir file");
            body.push_back(parseStatement());
        }
        getNextToken(); // '}'
        return body;
    }

    std::unique_ptr<ASTNode> parseIf() {
        const SourceLoc loc = here();
        getNextToken(); // 'if'
        expectToken('(', "Diharapkan '(' setelah 'if'");
        auto cond = parseExpression();
        expectToken(')', "Diharapkan ')' setelah kondisi if");
        if (CurTok == TOK_ARROW) getNextToken();
        auto thenBody = parseBlock();

        std::vector<std::unique_ptr<ASTNode>> elseBody;
        if (CurTok == TOK_ELSE) {
            getNextToken();
            if (CurTok == TOK_IF) {
                elseBody.push_back(parseIf()); // else if
            } else {
                if (CurTok == TOK_ARROW) getNextToken();
                elseBody = parseBlock();
            }
        }
        return at(std::make_unique<IfStmtAST>(std::move(cond), std::move(thenBody), std::move(elseBody)), loc);
    }

    // ---- Statements -------------------------------------------------------
    std::unique_ptr<ASTNode> parseStatement() {
        const SourceLoc stmtStart = here();

        // let x = ...;   const let x = ...;   const x = ...;   const int x = ...;
        if (CurTok == TOK_LET || CurTok == TOK_CONST) {
            bool isConst = (CurTok == TOK_CONST);
            getNextToken();
            if (isConst && CurTok == TOK_LET) getNextToken();
            std::string declType;
            if (isConst && CurTok == TOK_IDENTIFIER && isPrimitiveTypeName(lexer.IdentifierStr)) {
                declType = lexer.IdentifierStr;
                getNextToken();
            }
            const SourceLoc nameLoc = here();
            std::string varName = expectIdentifier(isConst ? "Diharapkan nama variabel setelah 'const'"
                                                           : "Diharapkan nama variabel setelah 'let'");
            expectToken('=', "Diharapkan '=' setelah variabel");
            auto initExpr = parseExpression();
            consumeSemicolon("Deklarasi variabel");
            return at(std::make_unique<VarDeclAST>(varName, std::move(initExpr), isConst, declType), nameLoc, stmtStart);
        }

        // if (kondisi) [->] { ... } [else if (...) [->] { ... }] [else [->] { ... }]
        if (CurTok == TOK_IF) {
            auto stmt = parseIf();
            if (CurTok == ';') getNextToken(); // ';' opsional setelah blok if
            return stmt;
        }

        // openClass::NamaClass as namaObjek [-> io { ... }];
        if (CurTok == TOK_OPENCLASS) {
            getNextToken();
            expectToken(TOK_SCOPE, "Diharapkan '::' setelah 'openClass'");
            const SourceLoc classLoc = here();
            std::string className = expectIdentifier("Diharapkan nama class setelah 'openClass::'");
            expectToken(TOK_AS, "Diharapkan 'as' setelah nama class");
            const SourceLoc objLoc = here();
            std::string objectName = expectIdentifier("Diharapkan nama objek setelah 'as'");

            std::vector<IoInit> ioInits;
            if (CurTok == TOK_ARROW) {
                getNextToken();
                if (CurTok != TOK_IDENTIFIER || lexer.IdentifierStr != "io")
                    error("Diharapkan 'io' setelah '->' pada pembuatan objek");
                requireIO("Blok 'io'");
                getNextToken();
                const SourceLoc open = here();
                expectToken('{', "Diharapkan '{' setelah 'io'");
                while (CurTok != '}') {
                    if (CurTok == TOK_EOF) errorAt(open, "Blok io '{' tidak ditutup: '}' tidak ditemukan sampai akhir file");
                    IoInit init;
                    init.loc = here();
                    init.field = expectIdentifier("Diharapkan nama field di dalam blok io");
                    expectToken('=', "Diharapkan '=' setelah nama field di blok io");
                    init.expr = parseExpression();
                    consumeSemicolon("assignment di blok io");
                    ioInits.push_back(std::move(init));
                }
                getNextToken(); // '}'
            }
            consumeSemicolon("pembuatan objek 'openClass'");
            auto node = std::make_unique<ObjectDeclAST>(className, objectName, std::move(ioInits));
            node->objLoc = objLoc;
            return at(std::move(node), classLoc, stmtStart);
        }

        if (CurTok == TOK_IDENTIFIER) {
            std::string name = lexer.IdentifierStr;
            const SourceLoc nameLoc = here();
            getNextToken();

            // Deklarasi bertipe eksplisit: int umur = ...;  str nama = ...;  char k = ...;
            if (isPrimitiveTypeName(name) && CurTok == TOK_IDENTIFIER) {
                const SourceLoc varLoc = here();
                std::string varName = lexer.IdentifierStr;
                getNextToken();
                expectToken('=', "Diharapkan '=' setelah nama variabel (deklarasi bertipe wajib memiliki nilai awal)");
                auto initExpr = parseExpression();
                consumeSemicolon("Deklarasi variabel");
                return at(std::make_unique<VarDeclAST>(varName, std::move(initExpr), false, name), varLoc, stmtStart);
            }

            // nama = ekspresi;
            if (CurTok == '=') {
                getNextToken();
                auto value = parseExpression();
                consumeSemicolon("assignment variabel");
                return at(std::make_unique<VarAssignAST>(name, std::move(value)), nameLoc);
            }

            // Console::println(...);
            if (CurTok == TOK_SCOPE) {
                if (name != "Console")
                    errorAt(nameLoc, "Namespace '" + name + "' tidak dikenali");
                getNextToken();
                const SourceLoc fnLoc = here();
                std::string fn = expectIdentifier("Diharapkan nama fungsi setelah 'Console::'");
                if (fn != "println")
                    errorAt(fnLoc, "Fungsi 'Console::" + fn + "' belum didukung");
                expectToken('(', "Diharapkan '(' setelah Console::println");
                auto expr = parseExpression();
                expectToken(')', "Diharapkan ')' setelah ekspresi");
                consumeSemicolon("pemanggilan Console::println");
                return at(std::make_unique<PrintAST>(std::move(expr)), nameLoc);
            }

            // objek.field = ekspresi;   objek.method(args);
            if (CurTok == '.') {
                getNextToken();
                const SourceLoc memberLoc = here();
                std::string field = expectIdentifier("Diharapkan nama field setelah '.'");
                if (CurTok == '(') {
                    getNextToken();
                    std::vector<std::unique_ptr<ASTNode>> args;
                    if (CurTok != ')') {
                        while (true) {
                            args.push_back(parseExpression());
                            if (CurTok == ',') { getNextToken(); continue; }
                            break;
                        }
                    }
                    expectToken(')', "Diharapkan ')' setelah argumen method");
                    consumeSemicolon("pemanggilan method");
                    auto node = std::make_unique<MethodCallAST>(name, field, std::move(args));
                    node->memberLoc = memberLoc;
                    return at(std::move(node), nameLoc);
                }
                expectToken('=', "Diharapkan '=' pada assignment field");
                auto value = parseExpression();
                consumeSemicolon("assignment field");
                auto node = std::make_unique<MemberAssignAST>(name, field, std::move(value));
                node->memberLoc = memberLoc;
                return at(std::move(node), nameLoc);
            }

            errorAt(nameLoc, "Statement tidak dikenali setelah '" + name + "'");
        }

        error("Statement tidak dikenali");
    }

    // ---- Nilai awal field: hanya literal yang cocok dengan tipe field -----
    void parseFieldInitializer(FieldInfo& f, const std::string& className) {
        const std::string where = "field '" + f.name + "' di class '" + className + "'";
        bool neg = false;
        if (CurTok == '-') { neg = true; getNextToken(); }
        if (f.typeName == "int") {
            if (CurTok != TOK_NUMBER || lexer.NumIsFloat)
                error("Nilai awal " + where + " harus literal int");
            double limit = neg ? 2147483648.0 : 2147483647.0;
            if (lexer.NumVal > limit)
                error("Nilai awal " + where + " di luar jangkauan int 32-bit");
            f.intInit = neg ? -(long long)lexer.NumVal : (long long)lexer.NumVal;
        } else if (f.typeName == "str") {
            if (neg || CurTok != TOK_STRING)
                error("Nilai awal " + where + " harus literal str");
            f.strInit = lexer.StringVal;
        } else { // char
            if (neg || CurTok != TOK_CHAR)
                error("Nilai awal " + where + " harus literal char");
            f.intInit = (long long)lexer.CharVal;
        }
        f.hasInit = true;
        getNextToken();
    }

    // ---- Method di dalam class --------------------------------------------
    // func nama([tipe param, ...]) -> void [->] { ... } [;]
    void parseMethod(const std::string& className, AccessLevel access,
                     const std::vector<FieldInfo>& fields, std::vector<MethodDecl>& methods) {
        getNextToken(); // 'func'
        const SourceLoc nameLoc = here();
        std::string name = expectIdentifier("Diharapkan nama method setelah 'func'");
        for (const auto& m : methods)
            if (m.name == name)
                errorAt(nameLoc, "Method '" + name + "' sudah dideklarasikan di class '" + className + "'");
        for (const auto& f : fields)
            if (f.name == name)
                errorAt(nameLoc, "Method '" + name + "' bernama sama dengan field di class '" + className + "'");

        expectToken('(', "Diharapkan '(' setelah nama method");
        std::vector<ParamInfo> params;
        if (CurTok != ')') {
            while (true) {
                const SourceLoc typeLoc = here();
                std::string type = expectIdentifier("Diharapkan tipe parameter");
                if (!isPrimitiveTypeName(type))
                    errorAt(typeLoc, "Tipe parameter '" + type + "' belum didukung (tersedia: int, str, char)");
                const SourceLoc pnameLoc = here();
                std::string pname = expectIdentifier("Diharapkan nama parameter setelah tipe");
                for (const auto& p : params)
                    if (p.name == pname)
                        errorAt(pnameLoc, "Parameter '" + pname + "' sudah dideklarasikan di scope ini");
                params.push_back(ParamInfo{type, pname, false});
                if (CurTok == ',') { getNextToken(); continue; }
                break;
            }
        }
        expectToken(')', "Diharapkan ')' setelah daftar parameter");
        expectToken(TOK_ARROW, "Diharapkan '->' sebelum tipe kembalian method");
        const SourceLoc retLoc = here();
        std::string ret = expectIdentifier("Diharapkan tipe kembalian method");
        if (ret != "void")
            errorAt(retLoc, "Method '" + name + "' mengembalikan '" + ret + "': saat ini hanya tipe 'void' yang didukung");
        if (CurTok == TOK_ARROW) getNextToken(); // '->' sebelum '{' opsional

        MethodDecl m;
        m.name = name;
        m.returnType = ret;
        m.params = std::move(params);
        m.access = access;
        m.loc = nameLoc;
        m.body = parseBlock();
        if (CurTok == ';') getNextToken(); // ';' opsional setelah '}' method
        methods.push_back(std::move(m));
    }

    // ---- Class declaration ------------------------------------------------
    // func Nama() -> class { [public: | private:] tipe nama; ... };
    std::unique_ptr<ASTNode> parseClassDecl() {
        expectToken(TOK_FUNC, "Diharapkan 'func'");
        const SourceLoc classLoc = here();
        std::string className = expectIdentifier("Diharapkan nama setelah 'func'");
        expectToken('(', "Diharapkan '(' setelah nama class");
        expectToken(')', "Diharapkan ')' setelah '('");
        expectToken(TOK_ARROW, "Diharapkan '->' setelah parameter");
        if (CurTok != TOK_CLASS)
            error("Saat ini hanya 'func Nama() -> class { ... };' yang didukung");
        getNextToken();
        currentClass = className; // error di dalam class (termasuk body method) menyertakan "Class:"
        const SourceLoc open = here();
        expectToken('{', "Diharapkan '{' setelah 'class'");

        std::vector<FieldInfo> fields;
        std::vector<MethodDecl> methods;
        AccessLevel access = AccessLevel::Public;
        while (CurTok != '}') {
            if (CurTok == TOK_EOF)
                errorAt(open, "Body class '" + className + "' tidak ditutup: '}' tidak ditemukan sampai akhir file");
            if (CurTok == TOK_PUBLIC || CurTok == TOK_PRIVATE) {
                access = (CurTok == TOK_PUBLIC) ? AccessLevel::Public : AccessLevel::Private;
                getNextToken();
                expectToken(':', "Diharapkan ':' setelah label akses");
                continue;
            }
            if (CurTok == TOK_FUNC) {
                parseMethod(className, access, fields, methods);
                continue;
            }
            if (CurTok != TOK_IDENTIFIER)
                error("Diharapkan tipe field atau '}' di dalam class '" + className + "'");

            std::string typeName = lexer.IdentifierStr;
            if (!isPrimitiveTypeName(typeName))
                error("Tipe field '" + typeName + "' belum didukung");
            getNextToken();
            const SourceLoc fieldLoc = here();
            std::string fieldName = expectIdentifier("Diharapkan nama field setelah tipe");
            for (const auto& f : fields)
                if (f.name == fieldName)
                    errorAt(fieldLoc, "Field '" + fieldName + "' sudah dideklarasikan di class '" + className + "'");
            for (const auto& m : methods)
                if (m.name == fieldName)
                    errorAt(fieldLoc, "Field '" + fieldName + "' bernama sama dengan method di class '" + className + "'");
            FieldInfo info{fieldName, typeName, (unsigned)fields.size(), access};
            if (CurTok == '=') { // nilai awal: tipe nama = literal;
                getNextToken();
                parseFieldInitializer(info, className);
            }
            consumeSemicolon("deklarasi field");
            fields.push_back(std::move(info));
        }
        getNextToken(); // '}'
        consumeSemicolon("deklarasi class");
        currentClass.clear();
        return at(std::make_unique<ClassDeclAST>(className, std::move(fields), std::move(methods)), classLoc);
    }

    // ---- Program ----------------------------------------------------------
    // module X; use A::B ...; func ... -> class {...}; entry main() { ... }
    std::unique_ptr<EntryPointAST> parseProgram() {
        // 1. Direktif: module Main / use Console::Orion / use Console::IO
        while (CurTok == TOK_MODULE || CurTok == TOK_USE) {
            bool isModule = (CurTok == TOK_MODULE);
            getNextToken();
            std::string path = expectIdentifier(isModule ? "Diharapkan nama modul setelah 'module'"
                                                         : "Diharapkan nama namespace setelah 'use'");
            while (CurTok == TOK_SCOPE) {
                getNextToken();
                path += "::" + expectIdentifier("Diharapkan identifier setelah '::'");
            }
            if (!isModule && path == "Console::IO") usesIO = true;
        }

        // 2. Deklarasi class
        std::vector<std::unique_ptr<ASTNode>> classDecls;
        while (CurTok == TOK_FUNC) {
            classDecls.push_back(parseClassDecl());
        }

        // 3. entry main() { ... }
        expectToken(TOK_ENTRY, "Diharapkan 'entry main()'");
        if (CurTok != TOK_IDENTIFIER || lexer.IdentifierStr != "main")
            error("Diharapkan 'main' setelah 'entry'");
        getNextToken();
        expectToken('(', "Diharapkan '(' setelah 'main'");
        expectToken(')', "Diharapkan ')' setelah '('");
        if (CurTok == TOK_ARROW) getNextToken(); // '->' sebelum '{' bersifat opsional
        const SourceLoc open = here();
        expectToken('{', "Diharapkan '{' untuk membuka entry main");

        std::vector<std::unique_ptr<ASTNode>> body;
        while (CurTok != '}') {
            if (CurTok == TOK_EOF) errorAt(open, "Blok entry main '{' tidak ditutup: '}' tidak ditemukan sampai akhir file");
            body.push_back(parseStatement());
        }
        getNextToken(); // '}'

        if (CurTok == ';') getNextToken(); // ';' opsional setelah '}' entry
        if (CurTok != TOK_EOF) error("Token tidak terduga setelah entry main");

        return std::make_unique<EntryPointAST>(std::move(classDecls), std::move(body));
    }
};

} // namespace Orion

#endif // ORION_PARSER_H
