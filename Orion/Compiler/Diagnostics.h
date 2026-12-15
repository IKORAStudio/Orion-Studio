#ifndef ORION_DIAGNOSTICS_H
#define ORION_DIAGNOSTICS_H

#include <exception>
#include <stdexcept>
#include <string>

namespace Orion {

// Lokasi di source (1-based). line == 0 berarti lokasi tidak diketahui; kolom dihitung dalam
// karakter (code point Unicode), tab dihitung 1 kolom.
struct SourceLoc {
    int line = 0;
    int col = 0;
    bool known() const { return line > 0; }
};

// Error compiler: deskripsi, class terkait (opsional), dan lokasi (opsional).
class OrionError : public std::runtime_error {
public:
    std::string description;
    std::string className; // kosong jika error tidak berkaitan dengan class tertentu
    SourceLoc loc;

    OrionError(const std::string& desc, SourceLoc where = {}, const std::string& cls = "")
        : std::runtime_error(desc), description(desc), className(cls), loc(where) {}
};

// Format tiga baris:
//   Error: <deskripsi>
//   Class: <nama class>              (hanya jika berkaitan dengan class)
//   Location: <file>:<baris>:<kolom> (hanya jika lokasi diketahui; tidak pernah diperkirakan)
inline std::string FormatDiagnostic(const OrionError& e, const std::string& file) {
    std::string out = "Error: " + e.description + "\n";
    if (!e.className.empty()) out += "Class: " + e.className + "\n";
    if (e.loc.known()) {
        out += "Location: " + file + ":" + std::to_string(e.loc.line);
        if (e.loc.col > 0) out += ":" + std::to_string(e.loc.col);
        out += "\n";
    }
    return out;
}

// Exception non-Orion (kegagalan internal): tanpa Class dan tanpa Location.
inline std::string FormatDiagnostic(const std::exception& e, const std::string& file) {
    if (const OrionError* oe = dynamic_cast<const OrionError*>(&e)) return FormatDiagnostic(*oe, file);
    return std::string("Error: ") + e.what() + "\n";
}

} // namespace Orion

#endif // ORION_DIAGNOSTICS_H
