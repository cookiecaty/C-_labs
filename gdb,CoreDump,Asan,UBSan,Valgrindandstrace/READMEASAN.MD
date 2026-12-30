29/12/2026 12:47. Còn 2 ngày nữa hết năm 2026

# ASan

Tài liệu tra cứu nhanh ASan

## 1. Môi trường & Chuẩn bị biên dịch

| Thành phần | Phiên bản / Cấu hình |
| :--- | :--- |
| **OS** | Ubuntu 24.04 LTS (x86_64) |
| **Compiler** | `g++` g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`) |

## ASan
*ASan có chức năng khi mà mình truy cập vào bộ nhớ ngoài sẽ báo lỗi.*
Ví dụ mình có đoạn code
```cpp
int a[3] = {10, 20, 30};
int z = a[3]; // Đọc lố 1 ô ra ngoài mảng
```
# Bố trí trong RAM: Bình thường vs. Khi bật ASan

### Bình thường

| `a[0]` | `a[1]` | `a[2]` | biến khác / dữ liệu rác |
| :---: | :---: | :---: | :---: |
| 10 | 20 | 30 | `???` (**`a[3]`** trỏ vào đây) |

> `a[3]` đọc trộm thành công, im re!


### Khi bật ASan

| REDZONE | `a[0]` | `a[1]` | `a[2]` | REDZONE | biến khác... |
| :---: | :---: | :---: | :---: | :---: | :---: |
| *(ASan gác)* | 10 | 20 | 30 | *(ASan gác — **`a[3]`** chọc vào đây)* | |

> `a[3]` chọc đúng vào **REDZONE** -> ASan báo lỗi ngay!

---
## Lệnh kiểm tra mà ASan tự chèn vào code
Khi mình viết một dòng
```cpp
int z = a[3]
```
Lúc biên dịch, g++ sẽ biến dòng đó thành 2 bước (viết dưới dạng giả lập C++)
```cpp
// Bước 1: Đoạn mã ASan tự chèn thêm ngay trước mọi lần đọc/ghi RAM
if (la_vung_co_doc(&a[3])) {
    in_bao_cao_loi_stack_buffer_overflow();
    exit(1); // Dừng chương trình ngay lập tức!
}

// Bước 2: Dòng code gốc của bạn (sẽ KHÔNG bao giờ được chạy nếu Bước 1 báo động)
int z = a[3];

```

>[!NOTE] Chính vì mọi phép đọc/ghi con trỏ và mảng trong chương trình đầu bị chèn thêm cái `if` ở bước 1, nên chương trình bật ASan chậm đi khoảng 2 lần

--- 

## Cú pháp
```bash
g++ -fsanitize=address a.cpp -o main
```
Cần cờ **-fsanitize=address** để chạy ASan

Ví dụ 

```cpp
#include <stdio.h>

void read() {
    int c[5] = {1,2,3,3};
    int z = c[5]; // Truy cập tràn ranh giới 
    printf("z = %d\n", z);
}

int main() {
    read();
}
```

``` bash
=================================================================
==208676==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x778cf6800034 at pc 0x5dbaac58e4ac bp 0x7fff0654dac0 sp 0x7fff0654dab0
READ of size 4 at 0x778cf6800034 thread T0
    #0 0x5dbaac58e4ab in read() (/home/milyy/Documents/c++_lab/test/main+0x14ab) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)
    #1 0x5dbaac58e54b in main (/home/milyy/Documents/c++_lab/test/main+0x154b) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)
    #2 0x778cf882a1c9 in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58
    #3 0x778cf882a28a in __libc_start_main_impl ../csu/libc-start.c:360
    #4 0x5dbaac58e1a4 in _start (/home/milyy/Documents/c++_lab/test/main+0x11a4) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)

Address 0x778cf6800034 is located in stack of thread T0 at offset 52 in frame
    #0 0x5dbaac58e278 in read() (/home/milyy/Documents/c++_lab/test/main+0x1278) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)

  This frame has 1 object(s):
    [32, 52) 'c' (line 4) <== Memory access at offset 52 overflows this variable
HINT: this may be a false positive if your program uses some custom stack unwind mechanism, swapcontext or vfork
      (longjmp and C++ exceptions *are* supported)
SUMMARY: AddressSanitizer: stack-buffer-overflow (/home/milyy/Documents/c++_lab/test/main+0x14ab) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc) in read()
Shadow bytes around the buggy address:
  0x778cf67ffd80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67ffe00: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67ffe80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67fff00: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67fff80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
=>0x778cf6800000: f1 f1 f1 f1 00 00[04]f3 f3 f3 f3 f3 00 00 00 00
  0x778cf6800080: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800100: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800180: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800200: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800280: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
Shadow byte legend (one shadow byte represents 8 application bytes):
  Addressable:           00
  Partially addressable: 01 02 03 04 05 06 07 
  Heap left redzone:       fa
  Freed heap region:       fd
  Stack left redzone:      f1
  Stack mid redzone:       f2
  Stack right redzone:     f3
  Stack after return:      f5
  Stack use after scope:   f8
  Global redzone:          f9
  Global init order:       f6
  Poisoned by user:        f7
  Container overflow:      fc
  Array cookie:            ac
  Intra object redzone:    bb
  ASan internal:           fe
  Left alloca redzone:     ca
  Right alloca redzone:    cb
==208676==ABORTING
```
## Phân tích dòng đầu tiên có: 
```bash
208676==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x778cf6800034 at pc 
```
1. `206876` là PID của tiến trình 
2. `stack-buffer-overflow` lỗi do stack-buffer-overflow


## Tiếp theo ta có:
```bash
READ of size 4 at 0x778cf6800034 thread T0
    #0 0x5dbaac58e4ab in read() (/home/milyy/Documents/c++_lab/test/main+0x14ab) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)
```
1. `READ of size 4 ` Hành động vi phạm là đọc, kích thước 4 byte (có thể là giá trị kiểu int hoặc float)
2. `thread T0` lỗi chương trình xảy ra ở main thread (T0). Ở đây lúc mình học mình cũng mắc phải không biết luồng nào luồng chính. Bạn cứ đặt luồng chính là luồng chương trình thực thi hàm main. Còn luồng phụ là bạn phải chủ động tạo thêm luồng trong code để chạy song song( ví dụ dùng std::thread, std::rasync,...)
3. `#0 0x5dbaac58e4ab in read()` lỗi xảy ra ở hàm read()

## Phân tích lỗi (Quan trọng nhất)
```bash
Address 0x778cf6800034 is located in stack of thread T0 at offset 52 in frame
    #0 0x5dbaac58e278 in read() (/home/milyy/Documents/c++_lab/test/main+0x1278) (BuildId: 194f49ddcd87c1f1856e097c8c4804a14600d4cc)

  This frame has 1 object(s):
    [32, 52) 'c' (line 4) <== Memory access at offset 52 overflows this variable
```
1. `'c' (line 4)` biến bị tràn tên c ở dòng 4 
2. [32, 52) vùng nhớ hợp lệ của bộ nhớ. Đối với thông tin này ta có vùng nhớ hợp lệ là 52-32 = 20 Byte. Với kích thước ở phần trên ta biết kích thước 4 byte thì với phần này ta sẽ đoán được mảng được khai báo như nào [Kiểu dữ liệu 4 byte] c[5];
3. Memory access at offset 52 overflows this variable Tức nghĩa là truy cập ở vùng nhớ byte 52, mà vùng nhớ hợp lệ là [32,52) nên có thể dự đoán gọi c[5] 
-> [32,36) (c[0]), [36,40) (c[1]), [40, 44) (c[2]), [44,48) (c[3]), [48,52) (c[4]) 


## Shadow byte để xem ASan đặt bẫy ở đây:

```bash
Shadow bytes around the buggy address:
  0x778cf67ffd80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67ffe00: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67ffe80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67fff00: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf67fff80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
=>0x778cf6800000: f1 f1 f1 f1 00 00[04]f3 f3 f3 f3 f3 00 00 00 00
  0x778cf6800080: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800100: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800180: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800200: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
  0x778cf6800280: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```
1. Ở đây 1 shadow byte = 8 byte 
> ***:** Ở đây trước đó mình có câu hỏi nếu mà gọi int c[5] tức là cấp 20 byte thì ASan sẽ làm gì.
** ASan sẽ cấp trọn 24 byte, nhưng giá trị shadow byte (từ 1 -> 7) để khóa chặt phần thừa còn lại
**Quy tắc cực kỳ gọn**: nếu 1 shadow byte mang giá trị k (từ 1 đến 7), điều đó có nghĩa là chỉ k byte đầu tiên trong cụm 8 byte đó là hợp lệ, còn 8 - k byte phía sau bị đánh độc (cấm truy cập).


