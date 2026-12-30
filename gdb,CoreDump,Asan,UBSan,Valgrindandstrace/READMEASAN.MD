29/12/2026 12:47. Còn 2 ngày nữa hết năm 2026

# ASan/UBSan

Tài liệu tra cứu nhanh ASan/UBSan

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

* Bình thường *
|  a[0]  |  a[1]  |  a[2]  |  biến khác / dữ liệu rác  |
|   10   |   20   |   30   |          ???              |
                             ^
                             a[3] trỏ vào đây -> đọc trộm thành công, im re!

* Khi bật Asan *
|  REDZONE  |  a[0]  |  a[1]  |  a[2]  |  REDZONE  |  biến khác...  |
|  (ASan gác ở đây) |   10   |   20   |   30   |  (ASan gác ở đây) |                |
                                         ^
                                         a[3] chọc đúng vào REDZONE!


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
