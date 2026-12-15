#ifndef ORION_CODEGEN_H
#define ORION_CODEGEN_H

#include "Diagnostics.h"
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Verifier.h>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace Orion {

// Structure untuk menyimpan nilai variabel beserta tipe datanya (Opaque Pointer Compatible)
struct Symbol {
    llvm::Value* value;
    llvm::Type* type;
    bool isConst = false;
    int depth = 0;             // kedalaman scope tempat variabel dideklarasikan
    std::string typeName;      // tipe Orion: int, str, char, bool
};

// ============================================================================
// 1. GLOBAL COMPILER STATE & SYMBOL TABLES
// ============================================================================
inline llvm::LLVMContext Context;
inline llvm::IRBuilder<> Builder(Context);
inline std::unique_ptr<llvm::Module> TheModule;

// Menyimpan symbol variabel (Value* dan Type*)
inline std::map<std::string, Symbol> NamedValues;

// Menyimpan registrasi tipe data Struct buatan pengguna
inline std::map<std::string, llvm::StructType*> StructTypes;

// Update Oktober, 23 2026
enum class AccessLevel {
    Public,
    Private
};

struct FieldInfo {
    std::string name;
    std::string typeName;
    unsigned index;
    AccessLevel access;
    // Nilai awal opsional dari deklarasi field: `int umur = 7;`, `str nama = "x";`, `char k = 'A';`
    // int dan char disimpan di intInit, str di strInit.
    bool hasInit = false;
    long long intInit = 0;
    std::string strInit;
};

// Parameter fungsi/method: tipe Orion (int/str/char), nama, dan apakah by-reference.
struct ParamInfo {
    std::string type;
    std::string name;
    bool isRef;
};

// Metadata method: dipanggil lewat instance (objek.method(...)). Parameter pertama LLVM adalah pointer ke objek.
struct MethodInfo {
    std::string name;
    std::string returnType;
    std::vector<ParamInfo> params;
    AccessLevel access = AccessLevel::Public;
    llvm::Function* fn = nullptr;
};

struct ClassInfo {
    llvm::StructType* llvmType = nullptr;
    std::vector<FieldInfo> fields;
    std::vector<MethodInfo> methods;
};

// Tabel class dan objek yang dibuat dari class tersebut.
inline std::map<std::string, ClassInfo> Classes;

struct ObjectInfo {
    std::string className;
    llvm::Value* storage = nullptr; // alamat penyimpanan objek pada stack function
    int depth = 0;                  // kedalaman scope tempat objek dibuat
};
inline std::map<std::string, ObjectInfo> Objects;
// ClassInfo maksudnya menyimpan metadata suatu class Orion
//llvmType Tipe struct LLVM yang mewakili layout objek
//FieldInfo::nama yaitu nama seperti nama, umur, atau kelas (tiga variabel seperti str, int, dan char)
// FieldInfo::typeName yaitu tipe Orion asli, misalnya int
// FieldInfo::access yaitu menyimpan status public atau private
// misalnya: func Siswa() -> class {
// public:
//  str nama;
//  int umur;
//  char kelas;
//};

// ===========================================
// Helper: Membuat instruksi alloca di awal (entry block) sebuah fungsi
inline llvm::AllocaInst* CreateEntryBlockAlloca(llvm::Function* TheFunction, 
                                                const std::string& VarName, 
                                                llvm::Type* Type) {
    llvm::IRBuilder<> TmpB(&TheFunction->getEntryBlock(), 
                           TheFunction->getEntryBlock().begin());
    return TmpB.CreateAlloca(Type, 0, VarName.c_str());
}

// Mengubah tipe data Orion yang dipakai sebagai field class menjadi tipe LLVM.
// Tahap ini mendukung int, str, dan char.
// char = code point Unicode (nilai tunggal, bukan byte). Dipakai iN dengan N=24 agar tetap berbeda dari int (i32).
constexpr unsigned CharBits = 24;
inline llvm::Type* CharTy() { return llvm::Type::getIntNTy(Context, CharBits); }

inline llvm::Type* GetOrionFieldType(const std::string& typeName) {
    if (typeName == "int")  return llvm::Type::getInt32Ty(Context);
    if (typeName == "str")  return llvm::PointerType::getUnqual(Context); // i8* / opaque ptr
    if (typeName == "char") return CharTy();
    throw OrionError("Tipe field '" + typeName + "' belum didukung");
}

// Error semantik; baris > 0 ditambahkan sebagai lokasi.
// Konteks method yang sedang di-generate: class dan pointer objek (self).
// Di dalam method, nama yang tidak ditemukan sebagai variabel lokal/parameter dicari sebagai field class ini.
inline std::string CurrentClassName;
inline llvm::Value* CurrentSelf = nullptr;

// Error semantik dengan lokasi. Di dalam body method, Class otomatis diisi dengan class tersebut.
[[noreturn]] inline void SemanticErrorIn(const std::string& cls, const std::string& msg, SourceLoc loc = {}) {
    throw OrionError(msg, loc, cls);
}
[[noreturn]] inline void SemanticError(const std::string& msg, SourceLoc loc = {}) {
    throw OrionError(msg, loc, CurrentClassName);
}

// Aturan default initialization field (seragam untuk setiap instance baru):
//   field dengan nilai awal -> nilai awal tersebut
//   int -> 0, char -> '\0', str -> "" (string kosong, bukan null pointer)
inline llvm::Value* CreateFieldInitialValue(const FieldInfo& f) {
    if (f.typeName == "int")
        return llvm::ConstantInt::get(llvm::Type::getInt32Ty(Context), (uint64_t)f.intInit, true);
    if (f.typeName == "char")
        return llvm::ConstantInt::get(CharTy(), (uint64_t)f.intInit);
    if (f.typeName == "str")
        return Builder.CreateGlobalStringPtr(f.hasInit ? f.strInit : std::string(), "field.default");
    SemanticError("Tipe field '" + f.typeName + "' belum didukung.");
}

// Mencari field pada class; melempar error yang informatif jika tidak ada atau private.
inline const FieldInfo& ResolveField(const ObjectInfo& obj, const std::string& objectName,
                                     const std::string& fieldName, SourceLoc loc) {
    const ClassInfo& classInfo = Classes.at(obj.className);
    auto it = std::find_if(classInfo.fields.begin(), classInfo.fields.end(),
        [&](const FieldInfo& f) { return f.name == fieldName; });
    if (it == classInfo.fields.end())
        SemanticErrorIn(obj.className, "Field '" + fieldName + "' tidak ditemukan di class '" + obj.className +
                        "' (objek '" + objectName + "')", loc);
    if (it->access == AccessLevel::Private)
        SemanticErrorIn(obj.className, "Field '" + fieldName + "' di class '" + obj.className + "' bersifat private", loc);
    return *it;
}

inline const FieldInfo* FindCurrentField(const std::string& name) {
    if (CurrentClassName.empty()) return nullptr;
    const ClassInfo& ci = Classes.at(CurrentClassName);
    for (const auto& f : ci.fields)
        if (f.name == name) return &f;
    return nullptr;
}

inline llvm::Value* CurrentFieldPtr(const FieldInfo& f) {
    const ClassInfo& ci = Classes.at(CurrentClassName);
    return Builder.CreateStructGEP(ci.llvmType, CurrentSelf, f.index, f.name + ".ptr");
}

// Tipe Orion dari tipe LLVM sebuah nilai: ptr=str, i32=int, i8=char, i1=bool (hasil perbandingan).
inline std::string OrionTypeName(llvm::Type* t) {
    if (t->isPointerTy())    return "str";
    if (t->isIntegerTy(32))  return "int";
    if (t->isIntegerTy(CharBits)) return "char";
    if (t->isIntegerTy(1))   return "bool";
    return "unknown";
}

// ============================================================================
// Runtime input (Console::IO). Fungsi helper dibuat sekali per modul, saat pertama dipakai.
//   __orion_read_line(prompt): tampilkan prompt (tanpa newline, di-flush), baca satu baris (CR diabaikan,
//     maksimum 1023 karakter; baris lebih panjang ditolak dan prompt diulang). EOF tanpa data -> pesan error + exit(1).
//   __orion_input_str : baris tidak kosong, jika kosong diminta ulang.
//   __orion_input_int : ketat -- tanda +/- opsional lalu digit saja, tanpa spasi, harus muat int 32-bit; jika tidak, diminta ulang.
//   __orion_input_char: tepat satu karakter Unicode (satu code point UTF-8 valid); jika tidak, diminta ulang.
// Semua pesan dicetak ke stdout. char: satu code point Unicode (UTF-8), divalidasi oleh runtime.
// ============================================================================
inline llvm::Function* GetReadLineFunction() {
    if (llvm::Function* Existing = TheModule->getFunction("__orion_read_line")) return Existing;
    llvm::Type* I8  = llvm::Type::getInt8Ty(Context);
    llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
    llvm::Type* I64 = llvm::Type::getInt64Ty(Context);
    llvm::Type* Ptr = llvm::PointerType::getUnqual(Context);
    llvm::Type* Void = llvm::Type::getVoidTy(Context);

    llvm::Function* F = llvm::Function::Create(
        llvm::FunctionType::get(Ptr, std::vector<llvm::Type*>{Ptr}, false),
        llvm::Function::InternalLinkage, "__orion_read_line", TheModule.get());
    llvm::FunctionCallee PrintfF = TheModule->getOrInsertFunction(
        "printf", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, true));
    llvm::FunctionCallee MallocF = TheModule->getOrInsertFunction(
        "malloc", llvm::FunctionType::get(Ptr, std::vector<llvm::Type*>{I64}, false));
    llvm::FunctionCallee GetcharF = TheModule->getOrInsertFunction(
        "getchar", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{}, false));
    llvm::FunctionCallee FflushF = TheModule->getOrInsertFunction(
        "fflush", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, false));
    llvm::FunctionCallee ExitF = TheModule->getOrInsertFunction(
        "exit", llvm::FunctionType::get(Void, std::vector<llvm::Type*>{I32}, false));

    auto IP = Builder.saveIP();
    auto mk = [&](const char* n) { return llvm::BasicBlock::Create(Context, n, F); };
    llvm::BasicBlock* entry = mk("entry");
    llvm::BasicBlock* promptBB = mk("prompt");
    llvm::BasicBlock* readcBB = mk("readc");
    llvm::BasicBlock* eofBB = mk("eof");
    llvm::BasicBlock* fatalBB = mk("fatal");
    llvm::BasicBlock* chkNL = mk("chk.nl");
    llvm::BasicBlock* chkCR = mk("chk.cr");
    llvm::BasicBlock* storeBB = mk("store");
    llvm::BasicBlock* putBB = mk("put");
    llvm::BasicBlock* longBB = mk("setlong");
    llvm::BasicBlock* finishBB = mk("finish");
    llvm::BasicBlock* tooLongBB = mk("toolong");
    llvm::BasicBlock* okBB = mk("ok");

    llvm::Value* promptArg = &*F->arg_begin();
    auto c32 = [&](long long v) { return llvm::ConstantInt::getSigned(I32, v); };

    Builder.SetInsertPoint(entry);
    llvm::AllocaInst* lenA = Builder.CreateAlloca(I32, nullptr, "len");
    llvm::AllocaInst* tlA = Builder.CreateAlloca(I32, nullptr, "toolong");
    llvm::AllocaInst* cA = Builder.CreateAlloca(I32, nullptr, "ch");
    llvm::Value* buf = Builder.CreateCall(MallocF, std::vector<llvm::Value*>{llvm::ConstantInt::get(I64, 1024)}, "buf");
    Builder.CreateBr(promptBB);

    Builder.SetInsertPoint(promptBB);
    Builder.CreateCall(PrintfF, std::vector<llvm::Value*>{Builder.CreateGlobalStringPtr("%s", "io.fmt"), promptArg});
    Builder.CreateCall(FflushF, std::vector<llvm::Value*>{llvm::ConstantPointerNull::get(llvm::PointerType::getUnqual(Context))});
    Builder.CreateStore(c32(0), lenA);
    Builder.CreateStore(c32(0), tlA);
    Builder.CreateBr(readcBB);

    Builder.SetInsertPoint(readcBB);
    llvm::Value* ch = Builder.CreateCall(GetcharF, std::vector<llvm::Value*>{}, "getc");
    Builder.CreateStore(ch, cA);
    Builder.CreateCondBr(Builder.CreateICmpEQ(ch, c32(-1), "iseof"), eofBB, chkNL);

    Builder.SetInsertPoint(eofBB); // EOF: baris parsial terakhir (tanpa newline) diterima, selain itu fatal
    llvm::Value* lenE = Builder.CreateLoad(I32, lenA);
    llvm::Value* tlE = Builder.CreateLoad(I32, tlA);
    llvm::Value* partial = Builder.CreateOr(Builder.CreateICmpNE(lenE, c32(0)), Builder.CreateICmpNE(tlE, c32(0)));
    Builder.CreateCondBr(partial, finishBB, fatalBB);

    Builder.SetInsertPoint(fatalBB);
    Builder.CreateCall(PrintfF, std::vector<llvm::Value*>{Builder.CreateGlobalStringPtr(
        "\nError: Akhir input (EOF) tercapai atau stdin gagal dibaca. Program dihentikan.\n", "io.eof")});
    Builder.CreateCall(ExitF, std::vector<llvm::Value*>{c32(1)});
    Builder.CreateUnreachable();

    Builder.SetInsertPoint(chkNL);
    llvm::Value* cNL = Builder.CreateLoad(I32, cA);
    Builder.CreateCondBr(Builder.CreateICmpEQ(cNL, c32(10)), finishBB, chkCR);

    Builder.SetInsertPoint(chkCR); // '\r' diabaikan (input CRLF)
    llvm::Value* cCR = Builder.CreateLoad(I32, cA);
    Builder.CreateCondBr(Builder.CreateICmpEQ(cCR, c32(13)), readcBB, storeBB);

    Builder.SetInsertPoint(storeBB);
    llvm::Value* lenS = Builder.CreateLoad(I32, lenA);
    Builder.CreateCondBr(Builder.CreateICmpSLT(lenS, c32(1023)), putBB, longBB);

    Builder.SetInsertPoint(putBB);
    llvm::Value* lenP = Builder.CreateLoad(I32, lenA);
    llvm::Value* cP = Builder.CreateLoad(I32, cA);
    llvm::Value* slot = Builder.CreateGEP(I8, buf, std::vector<llvm::Value*>{lenP}, "slot");
    Builder.CreateStore(Builder.CreateTrunc(cP, I8), slot);
    Builder.CreateStore(Builder.CreateAdd(lenP, c32(1)), lenA);
    Builder.CreateBr(readcBB);

    Builder.SetInsertPoint(longBB);
    Builder.CreateStore(c32(1), tlA);
    Builder.CreateBr(readcBB);

    Builder.SetInsertPoint(finishBB);
    llvm::Value* tlF = Builder.CreateLoad(I32, tlA);
    Builder.CreateCondBr(Builder.CreateICmpNE(tlF, c32(0)), tooLongBB, okBB);

    Builder.SetInsertPoint(tooLongBB);
    Builder.CreateCall(PrintfF, std::vector<llvm::Value*>{Builder.CreateGlobalStringPtr(
        "Input terlalu panjang (maksimum 1023 karakter).\n", "io.long")});
    Builder.CreateBr(promptBB);

    Builder.SetInsertPoint(okBB);
    llvm::Value* lenO = Builder.CreateLoad(I32, lenA);
    llvm::Value* endSlot = Builder.CreateGEP(I8, buf, std::vector<llvm::Value*>{lenO}, "endslot");
    Builder.CreateStore(llvm::ConstantInt::get(I8, 0), endSlot);
    Builder.CreateRet(buf);

    Builder.restoreIP(IP);
    if (llvm::verifyFunction(*F, &llvm::errs()))
        SemanticError("Internal: IR helper input (read_line) tidak valid");
    return F;
}

// Fungsi input bertipe: "int", "char", atau "str". Mengembalikan helper yang sesuai (dibuat saat pertama dipakai).
inline llvm::Function* GetInputFunction(const std::string& type) {
    std::string fname = "__orion_input_" + type;
    if (llvm::Function* Existing = TheModule->getFunction(fname)) return Existing;

    llvm::Function* ReadLineF = GetReadLineFunction();
    llvm::Type* I8  = llvm::Type::getInt8Ty(Context);
    llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
    llvm::Type* I64 = llvm::Type::getInt64Ty(Context);
    llvm::Type* Ptr = llvm::PointerType::getUnqual(Context);
    llvm::Type* RetTy = type == "int" ? I32 : type == "char" ? CharTy() : Ptr;

    llvm::Function* F = llvm::Function::Create(
        llvm::FunctionType::get(RetTy, std::vector<llvm::Type*>{Ptr}, false),
        llvm::Function::InternalLinkage, fname, TheModule.get());
    llvm::FunctionCallee PrintfF = TheModule->getOrInsertFunction(
        "printf", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, true));

    auto IP = Builder.saveIP();
    auto mk = [&](const char* n) { return llvm::BasicBlock::Create(Context, n, F); };
    llvm::BasicBlock* entry = mk("entry");
    llvm::BasicBlock* loopBB = mk("loop");
    llvm::BasicBlock* chk1BB = mk("chk1");
    llvm::BasicBlock* invalidBB = mk("invalid");
    llvm::BasicBlock* doneBB = mk("done");
    llvm::Value* promptArg = &*F->arg_begin();
    auto c8 = [&](unsigned v) { return llvm::ConstantInt::get(I8, v); };

    Builder.SetInsertPoint(entry);
    llvm::AllocaInst* endA = (type == "int") ? Builder.CreateAlloca(Ptr, nullptr, "endp") : nullptr;
    Builder.CreateBr(loopBB);

    Builder.SetInsertPoint(loopBB);
    llvm::Value* s = Builder.CreateCall(ReadLineF, std::vector<llvm::Value*>{promptArg}, "line");
    llvm::Value* c0 = Builder.CreateLoad(I8, s, "c0");
    Builder.CreateCondBr(Builder.CreateICmpEQ(c0, c8(0), "empty"), invalidBB, chk1BB);

    const char* msg = type == "int"  ? "Input tidak valid. Harap masukkan angka bulat.\n"
                    : type == "char" ? "Input tidak valid. Harap masukkan tepat satu karakter.\n"
                                     : "Input tidak boleh kosong.\n";

    if (type == "str") {
        Builder.SetInsertPoint(chk1BB);
        Builder.CreateBr(doneBB);
        Builder.SetInsertPoint(doneBB);
        Builder.CreateRet(s);
    } else if (type == "char") {
        // Tepat satu code point UTF-8 yang valid (dicek oleh runtime); selain itu diminta ulang.
        Builder.SetInsertPoint(chk1BB);
        llvm::FunctionCallee SingleF = TheModule->getOrInsertFunction(
            "orion_utf8_single", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, false));
        llvm::Value* cp = Builder.CreateCall(SingleF, std::vector<llvm::Value*>{s}, "cp");
        Builder.CreateCondBr(Builder.CreateICmpSLT(cp, llvm::ConstantInt::get(I32, 0)), invalidBB, doneBB);
        Builder.SetInsertPoint(doneBB);
        Builder.CreateRet(Builder.CreateTrunc(cp, CharTy()));
    } else { // int
        llvm::FunctionCallee StrtollF = TheModule->getOrInsertFunction(
            "strtoll", llvm::FunctionType::get(I64, std::vector<llvm::Type*>{Ptr, Ptr, I32}, false));
        llvm::BasicBlock* parseBB = mk("parse");

        Builder.SetInsertPoint(chk1BB);
        llvm::Value* isDigit = Builder.CreateAnd(Builder.CreateICmpUGE(c0, c8('0')), Builder.CreateICmpULE(c0, c8('9')));
        llvm::Value* isSign = Builder.CreateOr(Builder.CreateICmpEQ(c0, c8('-')), Builder.CreateICmpEQ(c0, c8('+')));
        Builder.CreateCondBr(Builder.CreateOr(isDigit, isSign), parseBB, invalidBB);

        Builder.SetInsertPoint(parseBB);
        llvm::Value* v = Builder.CreateCall(StrtollF,
            std::vector<llvm::Value*>{s, endA, llvm::ConstantInt::get(I32, 10)}, "val");
        llvm::Value* e = Builder.CreateLoad(Ptr, endA, "end");
        llvm::Value* advanced = Builder.CreateICmpNE(e, s);
        llvm::Value* last = Builder.CreateLoad(I8, e, "lastc");
        llvm::Value* atEnd = Builder.CreateICmpEQ(last, c8(0));
        llvm::Value* inRange = Builder.CreateAnd(
            Builder.CreateICmpSGE(v, llvm::ConstantInt::getSigned(I64, -2147483648LL)),
            Builder.CreateICmpSLE(v, llvm::ConstantInt::getSigned(I64, 2147483647LL)));
        Builder.CreateCondBr(Builder.CreateAnd(Builder.CreateAnd(advanced, atEnd), inRange), doneBB, invalidBB);

        Builder.SetInsertPoint(doneBB);
        Builder.CreateRet(Builder.CreateTrunc(v, I32));
    }

    Builder.SetInsertPoint(invalidBB);
    Builder.CreateCall(PrintfF, std::vector<llvm::Value*>{Builder.CreateGlobalStringPtr(msg, "io.invalid")});
    Builder.CreateBr(loopBB);

    Builder.restoreIP(IP);
    if (llvm::verifyFunction(*F, &llvm::errs()))
        SemanticError("Internal: IR helper input (" + type + ") tidak valid");
    return F;
}

// char -> str (UTF-8) lewat runtime orion_char_to_str. Char NUL menghasilkan string kosong.
inline llvm::Value* CharToStr(llvm::Value* ch) {
    llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
    llvm::Type* Ptr = llvm::PointerType::getUnqual(Context);
    llvm::FunctionCallee F = TheModule->getOrInsertFunction(
        "orion_char_to_str", llvm::FunctionType::get(Ptr, std::vector<llvm::Type*>{I32}, false));
    return Builder.CreateCall(F, std::vector<llvm::Value*>{Builder.CreateZExt(ch, I32, "char.cp")}, "char.str");
}

// Scope: setiap blok { ... } membuka scope baru. Nama yang dideklarasikan di dalam blok
// hilang saat blok selesai. Pencarian nama: scope terdalam dulu, lalu ke luar.
// Deklarasi ulang di scope yang sama adalah error; di scope dalam menyembunyikan (shadow) nama luar.
inline int CurrentScopeDepth = 0;

struct ScopeGuard {
    std::map<std::string, Symbol> savedValues;
    std::map<std::string, ObjectInfo> savedObjects;
    ScopeGuard() : savedValues(NamedValues), savedObjects(Objects) { ++CurrentScopeDepth; }
    ~ScopeGuard() { NamedValues = savedValues; Objects = savedObjects; --CurrentScopeDepth; }
};

// Memeriksa nama baru dan menyembunyikan nama yang sama dari scope luar (variabel/objek berbagi satu ruang nama).
inline void BindName(const std::string& name, SourceLoc loc, bool forObject) {
    auto v = NamedValues.find(name);
    if (v != NamedValues.end() && v->second.depth == CurrentScopeDepth)
        SemanticError(forObject ? "Nama '" + name + "' sudah dipakai oleh variabel di scope ini"
                                : "Variabel '" + name + "' sudah dideklarasikan di scope ini", loc);
    auto o = Objects.find(name);
    if (o != Objects.end() && o->second.depth == CurrentScopeDepth)
        SemanticError(forObject ? "Objek '" + name + "' sudah dideklarasikan di scope ini"
                                : "Nama '" + name + "' sudah dipakai oleh objek di scope ini", loc);
    NamedValues.erase(name);
    Objects.erase(name);
}

// Kondisi if/for: bool (i1) dipakai langsung, int dibandingkan dengan 0, tipe lain ditolak.
inline llvm::Value* ToCondition(llvm::Value* V, SourceLoc loc) {
    if (V->getType()->isIntegerTy(1)) return V;
    if (V->getType()->isIntegerTy(32))
        return Builder.CreateICmpNE(V, llvm::ConstantInt::get(Context, llvm::APInt(32, 0, true)), "cond");
    SemanticError("Kondisi harus bertipe bool atau int, bukan " + OrionTypeName(V->getType()), loc);
}

// ============================================================================
// 2. ABSTRACT SYNTAX TREE (AST) NODE DEFINITIONS
// ============================================================================
class ASTNode {
public:
    SourceLoc loc;    // lokasi utama untuk diagnostik node ini (nama, operator, atau keyword)
    SourceLoc start;  // awal ekspresi/pernyataan (untuk error yang menunjuk seluruh nilai)
    virtual ~ASTNode() = default;
    virtual llvm::Value* codegen() = 0;
    // Konteks tipe dari konsumen (deklarasi bertipe, assignment ke field/variabel, argumen method, blok io).
    // Hanya input `?("...")` yang memakainya untuk memilih konversi; node lain mengabaikannya.
    virtual void setInputType(const std::string&) {}
};

// --- Literals & Variables ---
class NumberLiteralAST : public ASTNode {
    double val;
    bool isFloat;
public:
    NumberLiteralAST(double v, bool f) : val(v), isFloat(f) {}
    llvm::Value* codegen() override {
        if (isFloat)
            SemanticError("Tipe float belum didukung (literal desimal ditolak)", loc);
        if (val > 2147483647.0)
            SemanticError("Literal int di luar jangkauan 32-bit (maksimum 2147483647)", loc);
        return llvm::ConstantInt::get(Context, llvm::APInt(32, (int)val, true));
    }
};

// Literal string menjadi string konstan global di modul LLVM.
class StringLiteralAST : public ASTNode {
    std::string value;
public:
    explicit StringLiteralAST(std::string v) : value(std::move(v)) {}
    llvm::Value* codegen() override {
        return Builder.CreateGlobalStringPtr(value, "str.literal");
    }
};

// Literal char disimpan sebagai code point Unicode (i24).
class CharacterLiteralAST : public ASTNode {
    uint32_t value; // code point Unicode
public:
    explicit CharacterLiteralAST(uint32_t v) : value(v) {}
    llvm::Value* codegen() override {
        return llvm::ConstantInt::get(CharTy(), value);
    }
};

class VariableExprAST : public ASTNode {
    std::string name;
public:
    VariableExprAST(const std::string& n) : name(n) {}
    llvm::Value* codegen() override {
        auto it = NamedValues.find(name);
        if (it == NamedValues.end()) {
            // Di dalam method: field instance dapat dipakai langsung lewat namanya.
            if (const FieldInfo* f = FindCurrentField(name))
                return Builder.CreateLoad(GetOrionFieldType(f->typeName), CurrentFieldPtr(*f), name);
            SemanticError("Variabel '" + name + "' belum dideklarasikan", loc);
        }
        const Symbol& sym = it->second;
        return Builder.CreateLoad(sym.type, sym.value, name + ".val");
    }
};

// --- Built-in Print: int, str, dan char ---
class PrintAST : public ASTNode {
    std::unique_ptr<ASTNode> Expr;
public:
    explicit PrintAST(std::unique_ptr<ASTNode> expr) : Expr(std::move(expr)) {}

    llvm::Value* codegen() override {
        llvm::Value* Val = Expr->codegen();
        if (!Val) return nullptr;

        llvm::Function* PrintfF = TheModule->getFunction("printf");
        if (!PrintfF)
            SemanticError("Internal: fungsi 'printf' belum terdaftar");

        const char* format = "%d\n";
        if (Val->getType()->isPointerTy()) {
            format = "%s\n";
        } else if (Val->getType()->isIntegerTy(CharBits)) {
            format = "%s\n";
            Val = CharToStr(Val); // char dicetak sebagai UTF-8
        } else if (Val->getType()->isIntegerTy(1)) {
            Val = Builder.CreateZExt(Val, llvm::Type::getInt32Ty(Context), "bool.promoted"); // bool dicetak 0/1
        } else if (!Val->getType()->isIntegerTy(32)) {
            SemanticError("Console::println belum mendukung tipe " + OrionTypeName(Val->getType()), Expr->start);
        }

        llvm::Value* FormatStr = Builder.CreateGlobalStringPtr(format, "fmt");
        return Builder.CreateCall(PrintfF, {FormatStr, Val}, "printtmp");
    }
};

// --- Penggabungan string: str + str, str + int, str + char (urutan bebas) ---
// Panjang hasil dihitung dengan snprintf(NULL, 0, ...), buffer dialokasikan dengan malloc,
// lalu diisi dengan snprintf. Format dibangun dari tipe operand: str=%s, int=%d, char=%s (setelah dikonversi ke UTF-8).
inline llvm::Value* CreateStringConcat(llvm::Value* L, llvm::Value* R, SourceLoc loc = {}) {
    llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
    llvm::Type* I64 = llvm::Type::getInt64Ty(Context);
    llvm::PointerType* Ptr = llvm::PointerType::getUnqual(Context);

    std::string fmt;
    std::vector<llvm::Value*> operands;
    for (llvm::Value* V : {L, R}) {
        llvm::Type* T = V->getType();
        if (T->isPointerTy()) {
            fmt += "%s";
        } else if (T->isIntegerTy(CharBits)) {
            fmt += "%s";
            V = CharToStr(V); // char digabung sebagai UTF-8
        } else if (T->isIntegerTy(1)) {
            fmt += "%d";
            V = Builder.CreateZExt(V, I32, "concat.bool");
        } else if (T->isIntegerTy(32)) {
            fmt += "%d";
        } else {
            SemanticError("Penggabungan string hanya mendukung operand str, int, dan char", loc);
        }
        operands.push_back(V);
    }

    llvm::FunctionCallee SnprintfF = TheModule->getOrInsertFunction(
        "snprintf", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr, I64, Ptr}, true));
    llvm::FunctionCallee MallocF = TheModule->getOrInsertFunction(
        "malloc", llvm::FunctionType::get(Ptr, std::vector<llvm::Type*>{I64}, false));

    llvm::Value* FmtStr = Builder.CreateGlobalStringPtr(fmt, "concat.fmt");

    std::vector<llvm::Value*> sizeArgs = {llvm::ConstantPointerNull::get(Ptr),
                                          llvm::ConstantInt::get(I64, 0), FmtStr};
    sizeArgs.insert(sizeArgs.end(), operands.begin(), operands.end());
    llvm::Value* Len = Builder.CreateCall(SnprintfF, sizeArgs, "concat.len");

    llvm::Value* Size = Builder.CreateAdd(Builder.CreateSExt(Len, I64, "concat.len64"),
                                          llvm::ConstantInt::get(I64, 1), "concat.size");
    llvm::Value* Buf = Builder.CreateCall(MallocF, std::vector<llvm::Value*>{Size}, "concat.buf");

    std::vector<llvm::Value*> writeArgs = {Buf, Size, FmtStr};
    writeArgs.insert(writeArgs.end(), operands.begin(), operands.end());
    Builder.CreateCall(SnprintfF, writeArgs, "concat.write");
    return Buf;
}

// --- Binary Operations: + - * / (int), perbandingan (int/char/bool/str), && || (bool), + untuk str ---
// Tipe operand diperiksa; hasil: int untuk aritmetika, str untuk concat, bool untuk perbandingan/logika.
// && dan || mengevaluasi kedua sisi (tanpa short-circuit).
class BinaryExprAST : public ASTNode {
    std::string op;
    std::unique_ptr<ASTNode> LHS, RHS;
public:
    BinaryExprAST(const std::string& op, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs)
        : op(op), LHS(std::move(lhs)), RHS(std::move(rhs)) {}
    llvm::Value* codegen() override {
        llvm::Value* L = LHS->codegen();
        llvm::Value* R = RHS->codegen();
        if (!L || !R) return nullptr;

        std::string lt = OrionTypeName(L->getType()), rt = OrionTypeName(R->getType());
        auto bad = [&]() {
            SemanticError("Operator '" + op + "' tidak mendukung operand bertipe " + lt + " dan " + rt, loc);
        };

        if (op == "+" && (lt == "str" || rt == "str")) return CreateStringConcat(L, R, loc);

        if (op == "&&" || op == "||") {
            if (lt != "bool" || rt != "bool") bad();
            return op == "&&" ? Builder.CreateAnd(L, R, "andtmp") : Builder.CreateOr(L, R, "ortmp");
        }

        if (op == "+" || op == "-" || op == "*" || op == "/") {
            if (lt != "int" || rt != "int") bad();
            if (op == "+") return Builder.CreateAdd(L, R, "addtmp");
            if (op == "-") return Builder.CreateSub(L, R, "subtmp");
            if (op == "*") return Builder.CreateMul(L, R, "multmp");
            return Builder.CreateSDiv(L, R, "divtmp");
        }

        if (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=") {
            if (lt != rt) bad();
            if (lt == "str") {
                // Perbandingan isi (bukan alamat) lewat strcmp: urutan byte UTF-8 = urutan code point.
                llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
                llvm::Type* Ptr = llvm::PointerType::getUnqual(Context);
                llvm::FunctionCallee StrcmpF = TheModule->getOrInsertFunction(
                    "strcmp", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr, Ptr}, false));
                llvm::Value* Cmp = Builder.CreateCall(StrcmpF, std::vector<llvm::Value*>{L, R}, "strcmp");
                llvm::Value* Zero = llvm::ConstantInt::get(I32, 0);
                if (op == "==") return Builder.CreateICmpEQ(Cmp, Zero, "streq");
                if (op == "!=") return Builder.CreateICmpNE(Cmp, Zero, "strne");
                if (op == "<")  return Builder.CreateICmpSLT(Cmp, Zero, "strlt");
                if (op == ">")  return Builder.CreateICmpSGT(Cmp, Zero, "strgt");
                if (op == "<=") return Builder.CreateICmpSLE(Cmp, Zero, "strle");
                return Builder.CreateICmpSGE(Cmp, Zero, "strge");
            }
            bool ordered = (op != "==" && op != "!=");
            if (lt != "int" && lt != "char" && lt != "bool") bad();
            if (lt == "bool" && ordered) bad();
            bool uns = (lt != "int"); // char dan bool dibandingkan sebagai unsigned
            if (op == "==") return Builder.CreateICmpEQ(L, R, "eqtmp");
            if (op == "!=") return Builder.CreateICmpNE(L, R, "netmp");
            if (op == "<")  return uns ? Builder.CreateICmpULT(L, R, "lttmp") : Builder.CreateICmpSLT(L, R, "lttmp");
            if (op == ">")  return uns ? Builder.CreateICmpUGT(L, R, "gttmp") : Builder.CreateICmpSGT(L, R, "gttmp");
            if (op == "<=") return uns ? Builder.CreateICmpULE(L, R, "letmp") : Builder.CreateICmpSLE(L, R, "letmp");
            return uns ? Builder.CreateICmpUGE(L, R, "getmp") : Builder.CreateICmpSGE(L, R, "getmp");
        }

        SemanticError("Operator '" + op + "' tidak dikenali", loc);
    }
};

// --- Input pengguna: ?("prompt") ---
// Tipe hasil mengikuti konteks (setInputType): deklarasi bertipe, field, variabel, parameter method.
// Tanpa konteks tipe (mis. `let x = ?(...)`) hasilnya str. Mengembalikan nilai hanya jika input valid.
class InputExprAST : public ASTNode {
    std::unique_ptr<ASTNode> prompt; // boleh null: tanpa prompt
    std::string targetType = "str";
public:
    InputExprAST(std::unique_ptr<ASTNode> p) : prompt(std::move(p)) {}
    void setInputType(const std::string& t) override { targetType = t; }
    llvm::Value* codegen() override {
        if (targetType != "int" && targetType != "str" && targetType != "char")
            SemanticError("Input '?' tidak mendukung tipe " + targetType + " (tersedia: int, str, char)", loc);
        llvm::Value* P;
        if (prompt) {
            P = prompt->codegen();
            if (!P) return nullptr;
            if (OrionTypeName(P->getType()) != "str")
                SemanticError("Prompt input harus bertipe str, bukan " + OrionTypeName(P->getType()), prompt->start);
        } else {
            P = Builder.CreateGlobalStringPtr("", "prompt.empty");
        }
        return Builder.CreateCall(GetInputFunction(targetType), std::vector<llvm::Value*>{P}, "input");
    }
};

// --- Negasi logika: !bool ---
class UnaryNotAST : public ASTNode {
    std::unique_ptr<ASTNode> Operand;
public:
    UnaryNotAST(std::unique_ptr<ASTNode> operand) : Operand(std::move(operand)) {}
    llvm::Value* codegen() override {
        llvm::Value* V = Operand->codegen();
        if (!V) return nullptr;
        if (!V->getType()->isIntegerTy(1))
            SemanticError("Operator '!' hanya untuk bool, bukan " + OrionTypeName(V->getType()), loc);
        return Builder.CreateNot(V, "nottmp");
    }
};

// --- Fungsi bawaan: to_int(x), to_str(x), len(s) ---
//   len: jumlah code point Unicode pada str (bukan jumlah byte); "héllo" = 5. Hasil int.
//   to_str: int/char/bool/str -> str.
//   to_int: int -> int, char -> kode byte, bool -> 0/1, str -> atoi (teks tidak valid menghasilkan 0;
//           versi tervalidasi untuk input pengguna menyusul di Tahap 4).
class ConversionAST : public ASTNode {
    std::string fn;
    std::unique_ptr<ASTNode> Operand;
public:
    ConversionAST(const std::string& f, std::unique_ptr<ASTNode> operand)
        : fn(f), Operand(std::move(operand)) {}
    llvm::Value* codegen() override {
        llvm::Value* V = Operand->codegen();
        if (!V) return nullptr;
        std::string t = OrionTypeName(V->getType());
        llvm::Type* I32 = llvm::Type::getInt32Ty(Context);
        llvm::PointerType* Ptr = llvm::PointerType::getUnqual(Context);

        if (fn == "to_str") {
            if (t == "str") return V;
            if (t == "char") return CharToStr(V);
            if (t == "int" || t == "bool")
                return CreateStringConcat(Builder.CreateGlobalStringPtr("", "conv.empty"), V, Operand->start);
        } else if (fn == "to_int") {
            if (t == "int") return V;
            if (t == "char" || t == "bool") return Builder.CreateZExt(V, I32, "conv.int");
            if (t == "str") {
                llvm::FunctionCallee AtoiF = TheModule->getOrInsertFunction(
                    "atoi", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, false));
                return Builder.CreateCall(AtoiF, std::vector<llvm::Value*>{V}, "conv.atoi");
            }
        }
        else if (fn == "len") {
            if (t == "str") {
                llvm::FunctionCallee LenF = TheModule->getOrInsertFunction(
                    "orion_str_len", llvm::FunctionType::get(I32, std::vector<llvm::Type*>{Ptr}, false));
                return Builder.CreateCall(LenF, std::vector<llvm::Value*>{V}, "strlen");
            }
            SemanticError("Fungsi 'len' hanya untuk str, bukan " + t, Operand->start);
        }
        SemanticError("Fungsi '" + fn + "' tidak dapat mengonversi tipe " + t, Operand->start);
    }
};

// --- Assignment variabel: nama = ekspresi; ---
class VarAssignAST : public ASTNode {
    std::string name;
    std::unique_ptr<ASTNode> valueExpr;
public:
    VarAssignAST(const std::string& n, std::unique_ptr<ASTNode> v)
        : name(n), valueExpr(std::move(v)) {}
    llvm::Value* codegen() override {
        auto it = NamedValues.find(name);
        if (it == NamedValues.end()) {
            if (const FieldInfo* f = FindCurrentField(name)) { // assignment field dari dalam method
                valueExpr->setInputType(f->typeName);
                llvm::Value* FV = valueExpr->codegen();
                if (!FV) return nullptr;
                if (OrionTypeName(FV->getType()) != f->typeName)
                    SemanticError("Tipe nilai tidak cocok untuk field '" + name +
                                  "' (tipe yang diharapkan: " + f->typeName + ")", valueExpr->start);
                Builder.CreateStore(FV, CurrentFieldPtr(*f));
                return FV;
            }
            SemanticError("Variabel '" + name + "' belum dideklarasikan", loc);
        }
        if (it->second.isConst)
            SemanticError("Variabel '" + name + "' bersifat const dan tidak dapat diubah setelah inisialisasi", loc);
        valueExpr->setInputType(it->second.typeName);
        llvm::Value* V = valueExpr->codegen();
        if (!V) return nullptr;
        std::string vt = OrionTypeName(V->getType());
        if (vt != it->second.typeName)
            SemanticError("Tipe nilai tidak cocok untuk variabel '" + name + "' (tipe variabel: " +
                          it->second.typeName + ", tipe nilai: " + vt + ")", valueExpr->start);
        Builder.CreateStore(V, it->second.value);
        return V;
    }
};

// --- Variable Declaration (let / const let / const) ---
class VarDeclAST : public ASTNode {
    std::string varName;
    std::unique_ptr<ASTNode> initExpr;
    bool isConst;
    std::string declType; // tipe eksplisit (`int x = ...;`), kosong jika diinferensikan (`let x = ...;`)
public:
    VarDeclAST(const std::string& name, std::unique_ptr<ASTNode> init, bool c = false,
               const std::string& dt = "")
        : varName(name), initExpr(std::move(init)), isConst(c), declType(dt) {}
    llvm::Value* codegen() override {
        if (!declType.empty()) initExpr->setInputType(declType);
        llvm::Value* InitVal = initExpr->codegen();
        if (!InitVal) return nullptr;

        std::string typeName = OrionTypeName(InitVal->getType());
        if (!declType.empty() && typeName != declType)
            SemanticError("Tipe nilai awal variabel '" + varName + "' tidak cocok (dideklarasikan " +
                          declType + ", nilai bertipe " + typeName + ")", initExpr->start);
        if (typeName == "unknown")
            SemanticError("Tipe nilai awal variabel '" + varName + "' tidak didukung", initExpr->start);
        BindName(varName, loc, false);

        llvm::Function* TheFunction = Builder.GetInsertBlock()->getParent();
        llvm::AllocaInst* Alloca = CreateEntryBlockAlloca(TheFunction, varName, InitVal->getType());
        Builder.CreateStore(InitVal, Alloca);

        Symbol sym;
        sym.value = Alloca;
        sym.type = InitVal->getType();
        sym.isConst = isConst;
        sym.depth = CurrentScopeDepth;
        sym.typeName = typeName;
        NamedValues[varName] = sym;
        return InitVal;
    }
};

// --- Custom Types (struct) ---
class StructDeclAST : public ASTNode {
    std::string structName;
    std::vector<std::pair<std::string, std::string>> fields;
public:
    StructDeclAST(const std::string& name, std::vector<std::pair<std::string, std::string>> f)
        : structName(name), fields(std::move(f)) {}
    llvm::Value* codegen() override {
        std::vector<llvm::Type*> elementTypes;
        for (const auto& field : fields) {
            if (field.first == "int")        elementTypes.push_back(llvm::Type::getInt32Ty(Context));
            else if (field.first == "float") elementTypes.push_back(llvm::Type::getFloatTy(Context));
            else if (field.first == "str")   elementTypes.push_back(llvm::PointerType::getUnqual(Context));
        }
        llvm::StructType* structTy = llvm::StructType::create(Context, elementTypes, structName);
        StructTypes[structName] = structTy;
        return nullptr;
    }
};

// --- Method class: data hasil parse (body belum di-generate) ---
struct MethodDecl {
    std::string name;
    std::string returnType;
    std::vector<ParamInfo> params;
    AccessLevel access = AccessLevel::Public;
    std::vector<std::unique_ptr<ASTNode>> body;
    SourceLoc loc; // lokasi nama method
};

// --- Class Declaration: field int/str/char (+ nilai awal) dan method void ---
class ClassDeclAST : public ASTNode {
    std::string className;
    std::vector<FieldInfo> fields;
    std::vector<MethodDecl> methodDecls;
public:
    ClassDeclAST(const std::string& name, std::vector<FieldInfo> f, std::vector<MethodDecl> m = {})
        : className(name), fields(std::move(f)), methodDecls(std::move(m)) {}

    llvm::Value* codegen() override {
        if (Classes.find(className) != Classes.end())
            SemanticErrorIn(className, "Class '" + className + "' sudah dideklarasikan", loc);

        std::vector<llvm::Type*> elementTypes;
        for (size_t i = 0; i < fields.size(); i++) {
            for (size_t j = 0; j < i; j++)
                if (fields[j].name == fields[i].name)
                    SemanticErrorIn(className, "Field '" + fields[i].name + "' sudah dideklarasikan di class '" + className + "'", loc);
            elementTypes.push_back(GetOrionFieldType(fields[i].typeName));
        }

        ClassInfo info;
        info.llvmType = llvm::StructType::create(Context, elementTypes, className);
        info.fields = fields;

        // Tahap 1: deklarasikan semua method (signature) agar body dapat merujuk class secara utuh.
        llvm::Type* I8Ptr = llvm::PointerType::getUnqual(Context);
        for (const auto& m : methodDecls) {
            if (m.returnType != "void")
                SemanticErrorIn(className, "Method '" + m.name + "' hanya mendukung tipe kembalian void", m.loc);
            std::vector<llvm::Type*> paramTys{I8Ptr}; // parameter pertama: pointer objek (self)
            for (const auto& p : m.params) paramTys.push_back(GetOrionFieldType(p.type));
            llvm::FunctionType* FT = llvm::FunctionType::get(llvm::Type::getVoidTy(Context), paramTys, false);
            MethodInfo mi;
            mi.name = m.name;
            mi.returnType = m.returnType;
            mi.params = m.params;
            mi.access = m.access;
            mi.fn = llvm::Function::Create(FT, llvm::Function::ExternalLinkage,
                                           className + "." + m.name, TheModule.get());
            info.methods.push_back(mi);
        }
        Classes[className] = info;

        // Tahap 2: generate body setiap method.
        for (size_t i = 0; i < methodDecls.size(); i++)
            GenerateMethodBody(methodDecls[i], info.methods[i].fn);
        return nullptr; // deklarasi class hanya mendaftarkan tipe/method, bukan instruksi runtime
    }

private:
    // Body method: scope terpisah (hanya self, parameter, dan variabel lokal); field diakses lewat nama.
    void GenerateMethodBody(MethodDecl& m, llvm::Function* F) {
        auto savedIP = Builder.saveIP();
        auto savedValues = NamedValues;
        auto savedObjects = Objects;
        int savedDepth = CurrentScopeDepth;
        std::string savedClass = CurrentClassName;
        llvm::Value* savedSelf = CurrentSelf;

        llvm::BasicBlock* BB = llvm::BasicBlock::Create(Context, "entry", F);
        Builder.SetInsertPoint(BB);
        NamedValues.clear();
        Objects.clear();
        CurrentScopeDepth = 0;
        CurrentClassName = className;

        auto argIt = F->arg_begin();
        argIt->setName("self");
        CurrentSelf = &*argIt;
        ++argIt;
        for (const auto& p : m.params) {
            llvm::Argument* arg = &*argIt;
            ++argIt;
            arg->setName(p.name);
            BindName(p.name, m.loc, false);
            llvm::AllocaInst* Alloca = CreateEntryBlockAlloca(F, p.name, arg->getType());
            Builder.CreateStore(arg, Alloca);
            Symbol sym;
            sym.value = Alloca;
            sym.type = arg->getType();
            sym.depth = CurrentScopeDepth;
            sym.typeName = p.type;
            NamedValues[p.name] = sym;
        }

        for (auto& stmt : m.body) stmt->codegen();
        Builder.CreateRetVoid();
        if (llvm::verifyFunction(*F, &llvm::errs()))
            SemanticError("IR method '" + className + "." + m.name + "' tidak valid", m.loc);

        NamedValues = savedValues;
        Objects = savedObjects;
        CurrentScopeDepth = savedDepth;
        CurrentClassName = savedClass;
        CurrentSelf = savedSelf;
        Builder.restoreIP(savedIP);
    }
};

// --- Satu baris di blok io: field = ekspresi; ---
struct IoInit {
    std::string field;
    std::unique_ptr<ASTNode> expr;
    SourceLoc loc; // lokasi nama field di blok io
};

// --- Membuat objek: openClass::NamaClass as namaObjek; ---
class ObjectDeclAST : public ASTNode {
    std::string className;
    std::string objectName;
    std::vector<IoInit> ioInits; // isi blok `-> io { ... }` (kosong jika tidak ada)
public:
    SourceLoc objLoc; // lokasi nama objek (loc = lokasi nama class)
    ObjectDeclAST(const std::string& cls, const std::string& obj, std::vector<IoInit> io = {})
        : className(cls), objectName(obj), ioInits(std::move(io)) {}

    llvm::Value* codegen() override {
        auto classIt = Classes.find(className);
        if (classIt == Classes.end())
            SemanticErrorIn(className, "Class '" + className + "' tidak ditemukan", loc);

        BindName(objectName, objLoc, true);

        llvm::Function* function = Builder.GetInsertBlock()->getParent();
        llvm::AllocaInst* storage = CreateEntryBlockAlloca(
            function, objectName, classIt->second.llvmType);
        // Setiap instance mendapat storage sendiri (alloca) dan diisi nilai awal per field:
        // nilai awal dari deklarasi, atau default (int 0, char '\0', str "").
        for (const auto& f : classIt->second.fields) {
            llvm::Value* ptr = Builder.CreateStructGEP(classIt->second.llvmType, storage, f.index,
                                                       objectName + "." + f.name + ".init");
            Builder.CreateStore(CreateFieldInitialValue(f), ptr);
        }
        Objects[objectName] = ObjectInfo{className, storage, CurrentScopeDepth};

        // Blok io: objek sudah dibuat (field bernilai awal/default); setiap baris dijalankan berurutan
        // dan hanya menulis ke objek ini. Tipe input mengikuti tipe field.
        for (auto& init : ioInits) {
            const FieldInfo& field = ResolveField(Objects[objectName], objectName, init.field, init.loc);
            init.expr->setInputType(field.typeName);
            llvm::Value* V = init.expr->codegen();
            if (!V) return nullptr;
            if (V->getType() != GetOrionFieldType(field.typeName))
                SemanticErrorIn(className, "Tipe nilai tidak cocok untuk field '" + init.field +
                                "' (tipe yang diharapkan: " + field.typeName + ")", init.expr->start);
            llvm::Value* ptr = Builder.CreateStructGEP(classIt->second.llvmType, storage, field.index,
                                                       objectName + "." + init.field + ".io");
            Builder.CreateStore(V, ptr);
        }
        return storage;
    }
};

// --- Membaca field objek: objek.field ---
class MemberExprAST : public ASTNode {
    std::string objectName;
    std::string fieldName;
public:
    SourceLoc memberLoc; // lokasi nama field (loc = lokasi nama objek)
    MemberExprAST(const std::string& obj, const std::string& field)
        : objectName(obj), fieldName(field) {}

    llvm::Value* codegen() override {
        auto objectIt = Objects.find(objectName);
        if (objectIt == Objects.end())
            SemanticError("Objek '" + objectName + "' belum dideklarasikan", loc);

        const FieldInfo& field = ResolveField(objectIt->second, objectName, fieldName, memberLoc);
        const ClassInfo& classInfo = Classes.at(objectIt->second.className);
        llvm::Value* fieldPtr = Builder.CreateStructGEP(
            classInfo.llvmType, objectIt->second.storage, field.index,
            objectName + "." + fieldName + ".ptr");
        return Builder.CreateLoad(GetOrionFieldType(field.typeName), fieldPtr, objectName + "." + fieldName);
    }
};

// --- Assignment ke field objek: objek.field = ekspresi; ---
class MemberAssignAST : public ASTNode {
    std::string objectName;
    std::string fieldName;
    std::unique_ptr<ASTNode> valueExpr;
public:
    SourceLoc memberLoc; // lokasi nama field (loc = lokasi nama objek)
    MemberAssignAST(const std::string& obj, const std::string& field,
                    std::unique_ptr<ASTNode> value)
        : objectName(obj), fieldName(field), valueExpr(std::move(value)) {}

    llvm::Value* codegen() override {
        auto objectIt = Objects.find(objectName);
        if (objectIt == Objects.end())
            SemanticError("Objek '" + objectName + "' belum dideklarasikan", loc);

        const FieldInfo& field = ResolveField(objectIt->second, objectName, fieldName, memberLoc);
        const ClassInfo& classInfo = Classes.at(objectIt->second.className);
        valueExpr->setInputType(field.typeName);
        llvm::Value* value = valueExpr->codegen();
        if (!value) return nullptr;
        if (value->getType() != GetOrionFieldType(field.typeName))
            SemanticErrorIn(objectIt->second.className, "Tipe nilai tidak cocok untuk field '" + fieldName +
                            "' (tipe yang diharapkan: " + field.typeName + ")", valueExpr->start);

        llvm::Value* fieldPtr = Builder.CreateStructGEP(
            classInfo.llvmType, objectIt->second.storage, field.index,
            objectName + "." + fieldName + ".ptr");
        Builder.CreateStore(value, fieldPtr);
        return value;
    }
};

// --- Pemanggilan method lewat instance: objek.method(args); ---
class MethodCallAST : public ASTNode {
    std::string objectName;
    std::string methodName;
    std::vector<std::unique_ptr<ASTNode>> args;
public:
    SourceLoc memberLoc; // lokasi nama method (loc = lokasi nama objek)
    MethodCallAST(const std::string& obj, const std::string& method,
                  std::vector<std::unique_ptr<ASTNode>> a)
        : objectName(obj), methodName(method), args(std::move(a)) {}

    llvm::Value* codegen() override {
        auto objectIt = Objects.find(objectName);
        if (objectIt == Objects.end())
            SemanticError("Objek '" + objectName + "' belum dideklarasikan", loc);

        const std::string& className = objectIt->second.className;
        const ClassInfo& classInfo = Classes.at(className);
        auto mit = std::find_if(classInfo.methods.begin(), classInfo.methods.end(),
            [&](const MethodInfo& m) { return m.name == methodName; });
        if (mit == classInfo.methods.end())
            SemanticErrorIn(className, "Method '" + methodName + "' tidak ditemukan di class '" + className +
                            "' (objek '" + objectName + "')", memberLoc);
        if (mit->access == AccessLevel::Private)
            SemanticErrorIn(className, "Method '" + methodName + "' di class '" + className + "' bersifat private", memberLoc);
        if (args.size() != mit->params.size())
            SemanticErrorIn(className, "Method '" + methodName + "' membutuhkan " + std::to_string(mit->params.size()) +
                            " argumen, diberikan " + std::to_string(args.size()), memberLoc);

        std::vector<llvm::Value*> callArgs{objectIt->second.storage}; // self = objek yang dipanggil
        for (size_t i = 0; i < args.size(); i++) {
            args[i]->setInputType(mit->params[i].type);
            llvm::Value* V = args[i]->codegen();
            if (!V) return nullptr;
            std::string actual = OrionTypeName(V->getType());
            if (actual != mit->params[i].type)
                SemanticErrorIn(className, "Argumen ke-" + std::to_string(i + 1) + " method '" + methodName +
                                "' bertipe " + actual + ", diharapkan " + mit->params[i].type, args[i]->start);
            callArgs.push_back(V);
        }
        Builder.CreateCall(mit->fn, callArgs); // method void: tidak ada nilai kembalian
        return nullptr;
    }
};

// --- Control Flow: If/Else Statement ---
class IfStmtAST : public ASTNode {
    std::unique_ptr<ASTNode> CondExpr;
    std::vector<std::unique_ptr<ASTNode>> ThenBody;
    std::vector<std::unique_ptr<ASTNode>> ElseBody;
public:
    IfStmtAST(std::unique_ptr<ASTNode> cond, 
              std::vector<std::unique_ptr<ASTNode>> thenB, 
              std::vector<std::unique_ptr<ASTNode>> elseB = {})
        : CondExpr(std::move(cond)), ThenBody(std::move(thenB)), ElseBody(std::move(elseB)) {}

    llvm::Value* codegen() override {
        llvm::Value* CondV = CondExpr->codegen();
        if (!CondV) return nullptr;

        CondV = ToCondition(CondV, CondExpr->start);

        llvm::Function* TheFunction = Builder.GetInsertBlock()->getParent();
        llvm::BasicBlock* ThenBB = llvm::BasicBlock::Create(Context, "then", TheFunction);
        llvm::BasicBlock* ElseBB = llvm::BasicBlock::Create(Context, "else");
        llvm::BasicBlock* MergeBB = llvm::BasicBlock::Create(Context, "ifcont");

        Builder.CreateCondBr(CondV, ThenBB, !ElseBody.empty() ? ElseBB : MergeBB);

        Builder.SetInsertPoint(ThenBB);
        { ScopeGuard scope; for (auto& stmt : ThenBody) stmt->codegen(); }
        Builder.CreateBr(MergeBB);

        if (!ElseBody.empty()) {
            ElseBB->insertInto(TheFunction); // Diperbarui untuk kompatibilitas LLVM modern
            Builder.SetInsertPoint(ElseBB);
            { ScopeGuard scope; for (auto& stmt : ElseBody) stmt->codegen(); }
            Builder.CreateBr(MergeBB);
        }

        MergeBB->insertInto(TheFunction); // Diperbarui untuk kompatibilitas LLVM modern
        Builder.SetInsertPoint(MergeBB);
        return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(Context));
    }
};

// --- Control Flow: For Loop Statement ---
class ForStmtAST : public ASTNode {
    std::unique_ptr<ASTNode> InitStmt;
    std::unique_ptr<ASTNode> CondExpr;
    std::unique_ptr<ASTNode> IncStmt;
    std::vector<std::unique_ptr<ASTNode>> LoopBody;
public:
    ForStmtAST(std::unique_ptr<ASTNode> init, std::unique_ptr<ASTNode> cond,
               std::unique_ptr<ASTNode> inc, std::vector<std::unique_ptr<ASTNode>> body)
        : InitStmt(std::move(init)), CondExpr(std::move(cond)), 
          IncStmt(std::move(inc)), LoopBody(std::move(body)) {}

    llvm::Value* codegen() override {
        llvm::Function* TheFunction = Builder.GetInsertBlock()->getParent();

        if (InitStmt) InitStmt->codegen();

        llvm::BasicBlock* CondBB = llvm::BasicBlock::Create(Context, "loop.cond", TheFunction);
        llvm::BasicBlock* BodyBB = llvm::BasicBlock::Create(Context, "loop.body");
        llvm::BasicBlock* IncBB  = llvm::BasicBlock::Create(Context, "loop.inc");
        llvm::BasicBlock* AfterBB = llvm::BasicBlock::Create(Context, "loop.after");

        Builder.CreateBr(CondBB);

        Builder.SetInsertPoint(CondBB);
        llvm::Value* CondV = CondExpr ? CondExpr->codegen() : llvm::ConstantInt::getTrue(Context);
        CondV = ToCondition(CondV, CondExpr ? CondExpr->start : SourceLoc{});
        Builder.CreateCondBr(CondV, BodyBB, AfterBB);

        BodyBB->insertInto(TheFunction); // Diperbarui
        Builder.SetInsertPoint(BodyBB);
        for (auto& stmt : LoopBody) stmt->codegen();
        Builder.CreateBr(IncBB);

        IncBB->insertInto(TheFunction); // Diperbarui
        Builder.SetInsertPoint(IncBB);
        if (IncStmt) IncStmt->codegen();
        Builder.CreateBr(CondBB);

        AfterBB->insertInto(TheFunction); // Diperbarui
        Builder.SetInsertPoint(AfterBB);
        return llvm::Constant::getNullValue(llvm::Type::getInt32Ty(Context));
    }
};

// --- Function Call ---
class CallExprAST : public ASTNode {
    std::string calleeName;
    std::vector<std::unique_ptr<ASTNode>> args;
public:
    CallExprAST(const std::string& callee, std::vector<std::unique_ptr<ASTNode>> a)
        : calleeName(callee), args(std::move(a)) {}

    llvm::Value* codegen() override {
        llvm::Function* CalleeF = TheModule->getFunction(calleeName);
        if (!CalleeF)
            SemanticError("Fungsi '" + calleeName + "' tidak ditemukan", loc);

        std::vector<llvm::Value*> ArgsV;
        for (unsigned i = 0, e = args.size(); i != e; ++i) {
            ArgsV.push_back(args[i]->codegen());
            if (!ArgsV.back()) return nullptr;
        }

        return Builder.CreateCall(CalleeF, ArgsV, "calltmp");
    }
};

// --- Function Declaration & Definition ---
class FunctionDeclAST : public ASTNode {
    std::string funcName;
    std::string returnType;
    std::vector<ParamInfo> params;
    std::vector<std::unique_ptr<ASTNode>> body;
public:
    FunctionDeclAST(const std::string& name, const std::string& retType,
                    std::vector<ParamInfo> p, std::vector<std::unique_ptr<ASTNode>> b)
        : funcName(name), returnType(retType), params(std::move(p)), body(std::move(b)) {}

    llvm::Value* codegen() override {
        llvm::Type* RetTy = llvm::Type::getVoidTy(Context);
        if (returnType == "int")        RetTy = llvm::Type::getInt32Ty(Context);
        else if (returnType == "float") RetTy = llvm::Type::getFloatTy(Context);
        else if (returnType == "str")   RetTy = llvm::PointerType::getUnqual(Context);

        std::vector<llvm::Type*> ParamTys;
        for (const auto& p : params) {
            llvm::Type* Ty = llvm::Type::getInt32Ty(Context);
            if (p.type == "float") Ty = llvm::Type::getFloatTy(Context);
            if (p.type == "str")   Ty = llvm::PointerType::getUnqual(Context);
            
            if (p.isRef && p.type != "str") Ty = llvm::PointerType::getUnqual(Context);
            ParamTys.push_back(Ty);
        }

        llvm::FunctionType* FT = llvm::FunctionType::get(RetTy, ParamTys, false);
        llvm::Function* TheFunction = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, funcName, TheModule.get());

        llvm::BasicBlock* BB = llvm::BasicBlock::Create(Context, "entry", TheFunction);
        Builder.SetInsertPoint(BB);
        NamedValues.clear();
        CurrentScopeDepth = 0;

        unsigned Idx = 0;
        for (auto& Arg : TheFunction->args()) {
            Arg.setName(params[Idx].name);
            // amanda rasya <3
            llvm::Type* ArgType = ParamTys[Idx];

            if (params[Idx].isRef) {
                NamedValues[params[Idx].name] = { &Arg, ArgType };
            } else {
                llvm::AllocaInst* Alloca = CreateEntryBlockAlloca(TheFunction, params[Idx].name, Arg.getType());
                Builder.CreateStore(&Arg, Alloca);
                NamedValues[params[Idx].name] = { Alloca, Arg.getType() };
            }
            Idx++;
        }

        llvm::Value* RetVal = nullptr;
        for (auto& stmt : body) {
            RetVal = stmt->codegen();
        }

        if (returnType == "void") {
            Builder.CreateRetVoid();
        } else if (RetVal) {
            Builder.CreateRet(RetVal);
        }

        llvm::verifyFunction(*TheFunction);
        return TheFunction;
    }
};

// --- Entry Point (entry main) ---
class EntryPointAST : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> classDeclarations;
    std::vector<std::unique_ptr<ASTNode>> body;
public:
    EntryPointAST(std::vector<std::unique_ptr<ASTNode>> declarations,
                  std::vector<std::unique_ptr<ASTNode>> b)
        : classDeclarations(std::move(declarations)), body(std::move(b)) {}
    llvm::Value* codegen() override {
        llvm::FunctionType* printfType = llvm::FunctionType::get(
            llvm::Type::getInt32Ty(Context),
            llvm::PointerType::getUnqual(Context),
            true
        );
        TheModule->getOrInsertFunction("printf", printfType);

        // Daftarkan semua class (tipe + method) sebelum menghasilkan kode entry main.
        // printf sudah terdaftar di atas karena body method boleh memakai Console::println.
        for (auto& declaration : classDeclarations) {
            declaration->codegen();
        }

        llvm::FunctionType* mainType = llvm::FunctionType::get(llvm::Type::getInt32Ty(Context), false);
        llvm::Function* mainFunc = llvm::Function::Create(mainType, llvm::Function::ExternalLinkage, "main", TheModule.get());

        llvm::BasicBlock* entryBB = llvm::BasicBlock::Create(Context, "entry", mainFunc);
        Builder.SetInsertPoint(entryBB);
        NamedValues.clear();
        CurrentScopeDepth = 0;
        Objects.clear();

        for (auto& stmt : body) {
            stmt->codegen();
        }

        Builder.CreateRet(llvm::ConstantInt::get(llvm::Type::getInt32Ty(Context), 0));
        llvm::verifyFunction(*mainFunc);
        return mainFunc;
    }
};

// ============================================================================
// 3. COMPILER INITIALIZATION HELPER
// ============================================================================
inline void InitializeOrionCompiler(const std::string& moduleName) {
    TheModule = std::make_unique<llvm::Module>(moduleName, Context);
}

inline void DumpLLVMIR() {
    TheModule->print(llvm::outs(), nullptr);
}

} // namespace Orion

#endif // ORION_CODEGEN_H