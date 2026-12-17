; ModuleID = 'MainModule'
source_filename = "MainModule"

@str.literal = private unnamed_addr constant [12 x i8] c"Hello world\00", align 1
@fmt = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

declare i32 @printf(ptr, ...)

define i32 @main() {
entry:
  %printtmp = call i32 (ptr, ...) @printf(ptr @fmt, ptr @str.literal)
  ret i32 0
}
