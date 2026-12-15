#!/usr/bin/env bash
# Jalankan dari folder yang berisi orion.exe dan folder tests/. Contoh: ./build.sh && ./run_tests.sh
pass=0; fail=0
for src in tests/pos/*.orion; do
  base="${src%.orion}"; rm -f output.ll output.exe
  if ! cmp_msg=$(./orion.exe "$src" 2>&1); then
    echo "FAIL $src [orion.exe gagal]: $cmp_msg"; fail=$((fail+1)); continue
  fi
  if [ ! -f output.exe ]; then
    echo "FAIL $src [output.exe tidak terbentuk; cek 'clang' ada di PATH]"; fail=$((fail+1)); continue
  fi
  if [ -f "$base.input" ]; then inp="$base.input"; else inp=/dev/null; fi
  ./output.exe < "$inp" 2>/dev/null | tr -d '\r' > /tmp/orion_out.txt
  if cmp -s /tmp/orion_out.txt "$base.expected"; then
    echo "PASS $src"; pass=$((pass+1))
  else
    echo "FAIL $src [output berbeda]"; diff /tmp/orion_out.txt "$base.expected" | head -5; fail=$((fail+1))
  fi
done
# Uji unit runtime C (orion_runtime.c ditulis oleh orion.exe saat kompilasi di atas)
if [ -f orion_runtime.c ] && [ -f tests/runtime_test.c ]; then
  if clang tests/runtime_test.c orion_runtime.c -o /tmp/orion_rt_test.exe 2>/dev/null && /tmp/orion_rt_test.exe >/dev/null; then
    echo "PASS tests/runtime_test.c"; pass=$((pass+1))
  else echo "FAIL tests/runtime_test.c"; fail=$((fail+1)); fi
fi
# Uji unit format diagnostik (Diagnostics.h berdiri sendiri, tanpa LLVM)
if [ -f tests/diagnostics_test.cpp ]; then
  if clang++ -std=c++17 -I. tests/diagnostics_test.cpp -o /tmp/orion_diag_test.exe 2>/dev/null && /tmp/orion_diag_test.exe >/dev/null; then
    echo "PASS tests/diagnostics_test.cpp"; pass=$((pass+1))
  else echo "FAIL tests/diagnostics_test.cpp"; fail=$((fail+1)); fi
fi
for src in tests/rt_fail/*.orion; do
  # Program berhasil dikompilasi, tetapi harus berhenti dengan error (exit != 0) dan pesan yang diharapkan.
  base="${src%.orion}"; rm -f output.ll output.exe
  if ! ./orion.exe "$src" >/dev/null 2>&1 || [ ! -f output.exe ]; then
    echo "FAIL $src [gagal dikompilasi]"; fail=$((fail+1)); continue
  fi
  ./output.exe < "$base.input" > /tmp/orion_rt.txt 2>&1; code=$?
  out=$(tr -d '\r' < /tmp/orion_rt.txt)
  if [ $code -ne 0 ] && grep -qF "$(cat "$base.expected_out")" <<<"$out"; then
    echo "PASS $src"; pass=$((pass+1))
  else echo "FAIL $src (exit=$code): $out"; fail=$((fail+1)); fi
done
for src in tests/neg/*.orion; do
  base="${src%.orion}"; err=$(./orion.exe "$src" 2>&1 >/dev/null); code=$?
  if [ $code -ne 0 ] && grep -qF "$(cat "$base.expected_err")" <<<"$err"; then
    echo "PASS $src"; pass=$((pass+1))
  else echo "FAIL $src (exit=$code): $err"; fail=$((fail+1)); fi
done
# Diagnostik: seluruh stderr harus persis sama (Error / Class / Location). @FILE@ = path berkas yang dikompilasi.
for src in tests/diag/*.orion; do
  base="${src%.orion}"
  # orion.exe (binary Windows) menulis stderr dengan CRLF; buang \r agar perbandingan tidak bergantung platform.
  want=$(sed "s#@FILE@#$src#g" "$base.expected_diag" | tr -d '\r')
  ./orion.exe "$src" >/dev/null 2>/tmp/orion_diag.txt; code=$?
  got=$(tr -d '\r' < /tmp/orion_diag.txt)
  if [ $code -ne 0 ] && [ "$got" = "$want" ]; then
    echo "PASS $src"; pass=$((pass+1))
  else echo "FAIL $src (exit=$code)"; echo "--- diharapkan"; echo "$want"; echo "--- didapat"; echo "$got"; fail=$((fail+1)); fi
done
echo "Hasil: $pass lulus, $fail gagal"; [ $fail -eq 0 ]
