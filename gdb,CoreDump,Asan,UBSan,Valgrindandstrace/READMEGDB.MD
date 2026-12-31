28/12/2026 17:42
Vậy là còn 3 ngày nữa là hết năm 2026

# GDB Debugging Notes 

Tài liệu tra cứu nhanh và nhật ký thực hành gỡ lỗi chương trình C++ bằng **GNU Debugger (GDB)** trên Linux.

**Phạm vi:**
- Biên dịch kèm thông tin debug (DWARF) và kiểm soát luồng thực thi.
- Truy vết `SIGSEGV`, đọc Call Stack, soi bộ nhớ thô và đặt hardware watchpoint.
- *Ngoài phạm vi:* Remote debugging qua `gdbserver`, kernel debugging (`kgdb`).

---

## 1. Môi trường & Chuẩn bị biên dịch

| Thành phần | Phiên bản / Cấu hình |
| :--- | :--- |
| **OS** | Ubuntu 24.04 LTS (x86_64) |
| **Compiler** | `g++` g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`) |
| **Debugger** | `gdb` GNU gdb (Ubuntu 15.1-1ubuntu1~24.04.1) 15.1`) |


### Biên dịch kèm debug symbols
Luôn bật `-g` để sinh bảng ánh xạ DWARF và giữ `-O0` để tránh trình biên dịch tối ưu hóa làm mất biến hoặc đảo thứ tự lệnh:

```bash
g++ -g -O0 -Wall -Wextra main.cpp -o main
```

### Khởi chạy GDB
```bash
# Chạy cơ bản
gdb ./main

# Mở kèm giao diện TUI (chia đôi màn hình code + lệnh)
gdb -tui ./main

# Truyền tham số dòng lệnh cho chương trình
gdb --args ./main arg1 arg2
```

> [!TIP]
> Nếu chương trình đọc input từ file, truyền hướng luồng trực tiếp bên trong GDB bằng lệnh: `run < input.txt`.

---

## 2. Bảng lệnh cốt lõi

GDB hỗ trợ viết tắt lệnh (`b`, `r`, `n`, `s`, `p`, `c`). Nhấn **Enter** trống để lặp lại lệnh ngay trước đó.

### Điểm dừng (Breakpoints & Watchpoints)
| Lệnh | Viết tắt | Tác dụng |
| :--- | :--- | :--- |
| `break 25` | `b 25` | Dừng tại dòng 25 của file hiện tại |
| `break solve` | `b solve` | Dừng tại đầu hàm `solve` |
| `break 25 if i == 100` | `b 25 if i == 100` | Chỉ dừng tại dòng 25 khi thỏa điều kiện |
| `watch x` | — | Dừng ngay khi giá trị tại địa chỉ biến `x` bị thay đổi |
| `info breakpoints` | `i b` | Liệt kê tất cả breakpoint/watchpoint và ID |
| `delete 1` | `d 1` | Xóa breakpoint có ID là `1` (`d` để xóa tất cả) |

### Điều hướng thực thi (Stepping)
| Lệnh | Viết tắt | Tác dụng |
| :--- | :--- | :--- |
| `run` | `r` | Bắt đầu chạy (hoặc chạy lại từ đầu) |
| `next` | `n` | Thực thi dòng hiện tại (**bước qua** hàm con) |
| `step` | `s` | Thực thi dòng hiện tại (**đi vào trong** hàm con) |
| `finish` | `fin` | Chạy hết hàm hiện tại và dừng tại nơi gọi nó |
| `until 40` | `u 40` | Chạy nhanh tới dòng 40 (thoát vòng lặp) |
| `continue` | `c` | Chạy tiếp đến breakpoint kế tiếp hoặc khi crash |

### Soi biến, Stack & Bộ nhớ
| Lệnh | Viết tắt | Tác dụng |
| :--- | :--- | :--- |
| `print x` | `p x` | In giá trị biến hoặc biểu thức (`p a[i] + 1`) |
| `print *ptr@10` | `p *ptr@10` | In 10 phần tử liên tiếp từ con trỏ `ptr` |
| `display x` | — | Tự động in `x` sau mỗi lần chương trình dừng |
| `backtrace` | `bt` | In toàn bộ Call Stack hiện tại |
| `frame 2` | `f 2` | Chuyển ngữ cảnh sang stack frame số `2` |
| `info locals` | `i locals` | In toàn bộ biến cục bộ của frame hiện tại |
| `x/16xw ptr` | — | Soi 16 word (4 byte) dạng hex bắt đầu từ `ptr` |
| `x/s ptr` | — | Đọc vùng nhớ tại `ptr` như C-string |
| `disas main` | — | Xem mã assembly của hàm `main` |
| `disas` | — | Xem mã assembly của toàn bộ chương trình |
---

## 3. Quy trình gỡ lỗi theo tình huống

### A. Truy vết Segmentation Fault (`SIGSEGV`)
Khi chương trình nhận tín hiệu `SIGSEGV`, GDB tự dừng tại lệnh gây lỗi:
```text
(gdb) bt            # Tìm frame đầu tiên thuộc mã nguồn của mình (bỏ qua libc/STL)
(gdb) f <num>       # Nhảy vào frame đó
(gdb) info locals   # Kiểm tra con trỏ NULL (0x0) hoặc chỉ số vượt biên
```

### B. Bắt lỗi ghi đè bộ nhớ (Memory Corruption)
Khi một biến đổi giá trị bất thường mà không rõ dòng nào tác động:
1. Dừng tại thời điểm biến đã được khởi tạo.
2. Gõ `watch <ten_bien>` (hoặc `watch *(int*)0x...` theo địa chỉ cụ thể).
3. Gõ `c` để chạy tiếp — GDB sẽ dừng ngay tại dòng vừa ghi đè địa chỉ đó và in giá trị cũ/mới.

### C. Thao tác nhanh trong chế độ TUI
- `Ctrl + X` rồi `A`: Bật / tắt giao diện TUI.
- `Ctrl + L`: Vẽ lại màn hình khi `stdout` làm vỡ khung hiển thị.
- `layout asm` / `layout regs`: Mở cửa sổ mã hợp ngữ và thanh ghi CPU.

---

## 4. Bài tập thực hành tái lập (Reproducible Case)

<details>
<summary><b>Mã nguồn mẫu: <code>bug.cpp</code> (Lỗi vượt biên mảng + Null pointer dereference)</b></summary>

```cpp
#include <iostream>
#include <vector>

int sum_prefix(const std::vector<int>& a, int n) {
    int s = 0;
    for (int i = 0; i <= n; ++i) { // Bug 1: i <= n đọc vượt biên a[3]
        s += a[i];
    }
    return s;
}

int main() {
    std::vector<int> v = {10, 20, 30};
    int* p = nullptr;
    int res = sum_prefix(v, v.size());
    std::cout << res << "\n";
    if (res > 50) *p = res; // Bug 2: SIGSEGV tại p = 0x0
    return 0;
}
```
</details>

**Các bước kiểm chứng:**
1. Biên dịch: `g++ -g -O0 bug.cpp -o bug`
2. Chạy `gdb -tui ./bug` → gõ `r` để bắt `SIGSEGV` → gõ `bt` và `p p`.
3. Đặt điều kiện dừng vòng lặp cuối: `b 7 if i == 3` → gõ `r` → gõ `p a`, `p i`, `p s`.
4. Dùng `fin` để thoát `sum_prefix` và kiểm tra giá trị trả về ở `main`.

---

## 5. Nhật ký thực nghiệm (Lab Evidence)

> [!NOTE]
> Dán output thực tế từ terminal sau khi chạy các lệnh kiểm chứng ở mục 4.

<details>
<summary><b>Output thực tế: Backtrace khi gặp SIGSEGV</b></summary>

```text
[Pending: Dán kết quả lệnh `bt` và `info locals` sau khi chạy `./bug` tại đây]
```
</details>

**Checklist hoàn thành lab:**
- [ ] Chạy được TUI và xử lý vỡ khung bằng `Ctrl + L`.
- [ ] Bắt được `SIGSEGV` và xác định đúng dòng lỗi bằng `bt` + `frame`.
- [ ] Đặt thành công conditional breakpoint (`b <line> if <cond>`).
- [ ] Bắt được thay đổi biến bằng `watch`.
- [ ] Đọc được vùng nhớ thô bằng lệnh `x/`.

---

## 6. Lỗi thường gặp & Giới hạn

> [!WARNING]
> **Biến bị báo `<optimized out>` hoặc con trỏ dòng nhảy ngược:** Do biên dịch kèm `-O2`/`-O3`. Cần biên dịch lại với `-g -O0` (hoặc `-Og` nếu muốn giữ mức tối ưu nhẹ thân thiện với debugger).

- **Thiếu symbol (`No debugging symbols found`):** Quên cờ `-g` lúc biên dịch, hoặc binary đã bị chạy `strip`.
- **Lỗi đọc vượt biên không gây crash ngay:** GDB chỉ dừng khi hệ điều hành gửi tín hiệu (`SIGSEGV`/`SIGABRT`). Với lỗi tràn bộ đệm âm thầm (silent out-of-bounds), nên kết hợp thêm AddressSanitizer khi biên dịch:
  ```bash
  g++ -g -O0 -fsanitize=address,undefined main.cpp -o main
  ```


>[!NOTE] Nguồn tham khảo https://cppcheatsheet.com/notes/debug/gdb.html