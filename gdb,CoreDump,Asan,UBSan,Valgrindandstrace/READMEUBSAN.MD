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