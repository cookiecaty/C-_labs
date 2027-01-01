30/12/2026 8:04 Vậy là nốt ngày mai đã hết năm

#UBSan

Tài liệu tra cứu nhanh UBSan

## 1. Môi trường & Chuẩn bị biên dịch

| Thành phần | Phiên bản / Cấu hình |
| :--- | :--- |
| **OS** | Ubuntu 24.04 LTS (x86_64) |
| **Compiler** | `g++` g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`) |

## UBSan 

## Luồng hoạt động của UBSan (`-fsanitize=undefined`)

```mermaid
flowchart TD
    A["C/C++ Source (phép cộng, shift, cast, truy cập mảng)"]
    B["Compiler Frontend & IR (GCC/Clang + -fsanitize=undefined)"]
    B1["Chèn nhánh kiểm tra UB trước phép toán nguy hiểm"]
    B2["Link với thư viện runtime (libubsan)"]
    C["Chạy binary trên Ubuntu 24.04 (CPU thực thi)"]
    D{"Điều kiện có hợp lệ?"}
    E["Đi thẳng vào phép toán gốc (overhead thấp)"]
    F["Nhảy vào handler của libubsan -> in lỗi ra stderr"]
    G{"Có bật -fno-sanitize-recover=all hoặc halt_on_error=1?"}
    H["Dừng chương trình ngay (exit code != 0)"]
    I["Chạy tiếp bình thường (mặc định, dễ trả về exit code = 0)"]

    A --> B
    B --> B1
    B --> B2
    B1 --> C
    B2 --> C
    C --> D
    D -- "Hợp lệ" --> E
    D -- "Vi phạm UB" --> F
    F --> G
    G -- "Có" --> H
    G -- "Không" --> I
```

### Tóm tắt 3 giai đoạn
1. **Biên dịch (`GCC/Clang + -fsanitize=undefined`):** Trình biên dịch chèn mã kiểm tra (instrumentation) ngay trước các phép toán có nguy cơ UB và link binary với `libubsan`.
2. **Thực thi (`CPU`):** Nếu biểu thức hợp lệ, chương trình đi thẳng vào phép toán gốc với overhead rất thấp.
3. **Bắt lỗi (`libubsan`):** Nếu phát hiện UB, handler in chi tiết lỗi ra `stderr`, đồng thời dừng ngay tiến trình nếu bật `-fno-sanitize-recover=all` hoặc `UBSAN_OPTIONS=halt_on_error=1`.

| Nhóm kiểm tra (Check Group) | Ví dụ lỗi điển hình | Tại sao nguy hiểm nếu không có UBSan? |
| :--- | :--- | :--- |
| **Số học & Bitwise** (`signed-integer-overflow`, `shift`, `integer-divide-by-zero`) | `INT_MAX + 1`, `1 << 32`, `x / 0` | Ở `-O2`, compiler có thể xóa luôn nhánh kiểm tra tràn số hoặc sinh kết quả khác nhau giữa x86 và ARM. |
| **Con trỏ & Alignment** (`null`, `alignment`, `object-size`) | `*nullptr`, ép `char*` lẻ địa chỉ sang `uint32_t*` | Trên x86_64, CPU tự chịu đựng unaligned load nên code chạy im lặng; sang ARM hoặc lệnh SIMD sẽ `SIGBUS`/`SIGSEGV`. |
| **Biên mảng & Kiểu dữ liệu** (`bounds`, `enum`, `bool`) | `pkt.header[4]` tràn sang field kế tiếp trong struct | ASan không bắt được lỗi tràn *bên trong cùng một struct* (intra-object), nhưng UBSan `bounds` bắt được ngay. |
| **Hàm & Vòng đời điều khiển** (`return`, `unreachable`, `vptr`) | Hàm non-void quên `return`, ép kiểu sai đa hình (`vptr`) | Trả về giá trị rác trong thanh ghi `eax`/`rax`, gây lỗi logic khó tái hiện. |


---
## Ví dụ biên dịch với UBSan


 ```cpp
#include <iostream>

int add(int a, int b) {
    return a + b;
}
//INT_MAX 2147483647 
int main() {
    std::cout << add(2147483647, 100) << '\n';
}

 ```
 ```bash 
 g++ -g -fsanitize=undefined a.cpp -o main
 ```
 #### Sẽ được báo lỗi tràn số 
 ```
 a.cpp:4:16: runtime error: signed integer overflow: 2147483647 + 100 cannot be represented in type 'int'
-2147483549 
```
---
# Lênh bỏ túi
| Lệnh / Cờ | Giải thích từng cờ | Dùng để kiểm chứng gì? |
| :--- | :--- | :--- |
| `g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-sanitize-recover=all main.cpp -o app` | `-O1`: tối ưu nhẹ; `-g`: giữ số dòng/symbol; `-fsanitize=undefined`: bật UBSan; `-fno-sanitize-recover=all`: dừng ngay khi gặp UB | Build chuẩn cho dev/CI để phát hiện UB và làm fail test ngay lập tức. |
| `g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all main.cpp -o app` | Ghép đồng thời ASan + UBSan | Cấu hình "vàng" chạy hàng ngày cho hầu hết dự án C/C++. |
| `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ./app` | `print_stacktrace=1`: in full call stack; `halt_on_error=1`: thoát ngay với exit code khác 0 | Điều khiển hành vi runtime của UBSan mà không cần biên dịch lại. |
| `g++ -std=c++20 -O2 -fsanitize=undefined -fsanitize-trap=undefined main.cpp -o app` | `-fsanitize-trap=undefined`: sinh lệnh trap CPU (`SIGILL`) thay vì link `libubsan` | Kiểm chứng cơ chế hardening nhẹ cho môi trường không có `libubsan`. |


---
### Từ điển thuật ngữ 

| Thuật ngữ | Định nghĩa |
| :--- | :--- |
| **Undefined Behavior (UB)** | Hành vi mà chuẩn C/C++ không định nghĩa kết quả; trình biên dịch được phép giả định nó không bao giờ xảy ra để tối ưu hóa. |
| **Instrumentation** | Kỹ thuật trình biên dịch tự động chèn thêm mã máy kiểm tra vào chương trình trong quá trình biên dịch. |
| **Signed Integer Overflow** | Phép toán trên số nguyên có dấu vượt ngoài dải `[INT_MIN, INT_MAX]`. Trong C/C++, tràn số nguyên có dấu là **UB**, còn tràn số nguyên không dấu (`unsigned`) là wrap-around hợp lệ (modulo 2^N). |
| **Memory Alignment** | Yêu cầu địa chỉ bộ nhớ của một biến phải chia hết cho kích thước căn lề của nó (ví dụ `uint32_t` thường yêu cầu địa chỉ chia hết cho `4`). |
| **Recoverable vs. Fatal Check (`-fno-sanitize-recover=all`)** | Chế độ cho phép chương trình chạy tiếp sau khi in lỗi UB (mặc định) so với chế độ dừng ngay lập tức với mã thoát khác `0`. |
| **Intra-object Out-of-Bounds** | Truy cập vượt biên một mảng nằm bên trong một `struct`, lấn sang vùng nhớ của trường (`field`) khác cùng `struct` đó — lỗi mà ASan thường bỏ sót nhưng UBSan `bounds` bắt được. |