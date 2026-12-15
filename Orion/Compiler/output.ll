; ModuleID = 'MainModule'
source_filename = "MainModule"

%Siswa = type { ptr, i32 }

@str.literal = private unnamed_addr constant [12 x i8] c"Nama saya: \00", align 1
@concat.fmt = private unnamed_addr constant [5 x i8] c"%s%s\00", align 1
@str.literal.1 = private unnamed_addr constant [9 x i8] c", umur: \00", align 1
@concat.fmt.2 = private unnamed_addr constant [5 x i8] c"%s%s\00", align 1
@concat.fmt.3 = private unnamed_addr constant [5 x i8] c"%s%d\00", align 1
@str.literal.4 = private unnamed_addr constant [8 x i8] c" tahun.\00", align 1
@concat.fmt.5 = private unnamed_addr constant [5 x i8] c"%s%s\00", align 1
@fmt = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@field.default = private unnamed_addr constant [1 x i8] zeroinitializer, align 1
@str.literal.6 = private unnamed_addr constant [6 x i8] c"Fitra\00", align 1

declare i32 @printf(ptr, ...)

define void @Siswa.intro(ptr %self) {
entry:
  %nama.ptr = getelementptr inbounds nuw %Siswa, ptr %self, i32 0, i32 0
  %nama = load ptr, ptr %nama.ptr, align 8
  %concat.len = call i32 (ptr, i64, ptr, ...) @snprintf(ptr null, i64 0, ptr @concat.fmt, ptr @str.literal, ptr %nama)
  %concat.len64 = sext i32 %concat.len to i64
  %concat.size = add i64 %concat.len64, 1
  %concat.buf = call ptr @malloc(i64 %concat.size)
  %concat.write = call i32 (ptr, i64, ptr, ...) @snprintf(ptr %concat.buf, i64 %concat.size, ptr @concat.fmt, ptr @str.literal, ptr %nama)
  %concat.len1 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr null, i64 0, ptr @concat.fmt.2, ptr %concat.buf, ptr @str.literal.1)
  %concat.len642 = sext i32 %concat.len1 to i64
  %concat.size3 = add i64 %concat.len642, 1
  %concat.buf4 = call ptr @malloc(i64 %concat.size3)
  %concat.write5 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr %concat.buf4, i64 %concat.size3, ptr @concat.fmt.2, ptr %concat.buf, ptr @str.literal.1)
  %umur.ptr = getelementptr inbounds nuw %Siswa, ptr %self, i32 0, i32 1
  %umur = load i32, ptr %umur.ptr, align 4
  %concat.len6 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr null, i64 0, ptr @concat.fmt.3, ptr %concat.buf4, i32 %umur)
  %concat.len647 = sext i32 %concat.len6 to i64
  %concat.size8 = add i64 %concat.len647, 1
  %concat.buf9 = call ptr @malloc(i64 %concat.size8)
  %concat.write10 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr %concat.buf9, i64 %concat.size8, ptr @concat.fmt.3, ptr %concat.buf4, i32 %umur)
  %concat.len11 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr null, i64 0, ptr @concat.fmt.5, ptr %concat.buf9, ptr @str.literal.4)
  %concat.len6412 = sext i32 %concat.len11 to i64
  %concat.size13 = add i64 %concat.len6412, 1
  %concat.buf14 = call ptr @malloc(i64 %concat.size13)
  %concat.write15 = call i32 (ptr, i64, ptr, ...) @snprintf(ptr %concat.buf14, i64 %concat.size13, ptr @concat.fmt.5, ptr %concat.buf9, ptr @str.literal.4)
  %printtmp = call i32 (ptr, ...) @printf(ptr @fmt, ptr %concat.buf14)
  ret void
}

declare i32 @snprintf(ptr, i64, ptr, ...)

declare ptr @malloc(i64)

define i32 @main() {
entry:
  %siswa1 = alloca %Siswa, align 8
  %siswa1.nama.init = getelementptr inbounds nuw %Siswa, ptr %siswa1, i32 0, i32 0
  store ptr @field.default, ptr %siswa1.nama.init, align 8
  %siswa1.umur.init = getelementptr inbounds nuw %Siswa, ptr %siswa1, i32 0, i32 1
  store i32 0, ptr %siswa1.umur.init, align 4
  %siswa1.nama.ptr = getelementptr inbounds nuw %Siswa, ptr %siswa1, i32 0, i32 0
  store ptr @str.literal.6, ptr %siswa1.nama.ptr, align 8
  %siswa1.umur.ptr = getelementptr inbounds nuw %Siswa, ptr %siswa1, i32 0, i32 1
  store i32 17, ptr %siswa1.umur.ptr, align 4
  call void @Siswa.intro(ptr %siswa1)
  ret i32 0
}
