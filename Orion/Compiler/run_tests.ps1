# Jalankan dari folder yang berisi orion.exe dan file test_*.orion
$tests = @(
    @{ File = "test_field.orion";      Expected = @("OrionOS", "42", "O") },
    @{ File = "test_concat.orion";     Expected = @("OrionOS", "Versi 42", "Huruf O", "Kelas: XI-A umur 42!", "7") },
    @{ File = "test_print_int.orion";  Expected = @("15", "17") },
    @{ File = "test_print_char.orion"; Expected = @("Z", "", "x") },
    @{ File = "test_class.orion";      Expected = @("=== Biodata Siswa ===", "Nama: Fitra", "Umur: 17", "Kelas: XI-A") }
)
foreach ($t in $tests) {
    Remove-Item output.exe -ErrorAction SilentlyContinue
    .\orion.exe $t.File | Out-Null
    if (-not (Test-Path output.exe)) { Write-Host "[FAIL] $($t.File): compile gagal"; continue }
    $actual = @(.\output.exe)
    $ok = ($actual.Count -eq $t.Expected.Count)
    if ($ok) { for ($i = 0; $i -lt $actual.Count; $i++) { if ($actual[$i] -ne $t.Expected[$i]) { $ok = $false } } }
    if ($ok) { Write-Host "[PASS] $($t.File)" } else { Write-Host "[FAIL] $($t.File)"; $actual }
}
