1/1/2027 20:15 Chúc mừng năm 2027

# Valgrind

- Khác với `ASan/UBSan` (yêu cầu trình biên dịch chèn code kiểm tra ngay lúc biên dịch), Valgrind là một nền tảng Dynamic Binary Instrumentation (DBI).

- Khi bạn chạy `valgrind ./app`, Valgrind không để CPU chạy trực tiếp binary của bạn. Thay vào đó, nó đọc mã máy `(ELF)` của chương trình, dịch từng khối lệnh sang một ngôn ngữ trung gian `(VEX IR)`, chèn thêm mã theo dõi của công cụ Memcheck, rồi chạy trên một `"CPU ảo" (JIT)` ngay trong tiến trình đó.

- Nhờ cơ chế này, bạn không cần biên dịch lại chương trình (thậm chí soi được cả thư viện .so bên thứ 3 đã biên dịch sẵn).
Cái giá phải trả: chương trình chạy chậm hơn khoảng 10x–30x và tốn thêm bộ nhớ cho `Shadow Memory`.

## 1. Môi trường & Chuẩn bị biên dịch

| Thành phần | Phiên bản / Cấu hình |
| :--- | :--- |
| **OS** | Ubuntu 24.04 LTS (x86_64) |
| **Compiler** | `g++` g++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`) |

## Luồng hoạt động của Valgrind
## Luồng hoạt động của Valgrind Memcheck

```mermaid
flowchart TD
    A["Binary ELF (build với -g -O0/-O1, KHÔNG bật ASan)"]
    B["Valgrind Core (DBI / VEX IR)<br/>valgrind --tool=memcheck ./app"]
    B1["Chặn (intercept) malloc/free/new/delete của glibc"]
    B2["Dịch mã máy sang VEX IR và chèn lệnh kiểm tra bộ nhớ"]
    C["Memcheck Shadow Memory<br/>(Theo dõi MỌI byte bộ nhớ & thanh ghi CPU)"]
    C1["A-bit (Addressability)<br/>Byte có hợp lệ để đọc/ghi? (Stack/Heap đã cấp phát?)"]
    C2["V-bit (Validity / Definedness)<br/>Từng bit đã được khởi tạo chưa?"]
    D["Linux Kernel (thực thi syscall thật)"]
    E{"Đọc/ghi sai A-bit hoặc rẽ nhánh trên V-bit rác?"}
    F["Báo lỗi chi tiết kèm stack trace ra stderr"]
    G["Thực thi bình thường"]

    A --> B
    B --> B1
    B --> B2
    B1 --> C
    B2 --> C
    C --> C1
    C --> C2
    C1 --> D
    C2 --> D
    D --> E
    E -- "Có" --> F
    E -- "Không" --> G
```

### Tóm tắt 4 giai đoạn
1. **Đầu vào (`Binary ELF`):** Build với `-g -O0/-O1` và **không** bật ASan (hai công cụ không chạy chung với nhau).
2. **Dịch động (`Valgrind Core / VEX IR`):** Chặn các hàm cấp phát/giải phóng của `glibc`, dịch mã máy sang `VEX IR` và chèn mã kiểm tra bộ nhớ mà không cần biên dịch lại.
3. **Shadow Memory (`Memcheck`):** Theo dõi hai lớp trạng thái cho mọi byte bộ nhớ và thanh ghi CPU:
   - **A-bit (Addressability):** Vùng nhớ có được phép đọc/ghi hợp lệ hay không.
   - **V-bit (Validity / Definedness):** Từng bit dữ liệu đã được khởi tạo hay còn mang giá trị rác.
4. **Thực thi (`Linux Kernel`):** Gọi syscall thật; nếu phát hiện vi phạm A-bit hoặc dùng V-bit rác để rẽ nhánh, Memcheck in lỗi chi tiết kèm stack trace ra `stderr`.

---
## Các nhóm lỗi valgrind bắt
| Nhóm lỗi | Thông báo điển hình của Memcheck | Cơ chế phát hiện |
| --- | --- | --- |
| Đọc/ghi ngoài biên & Use-After-Free | `Invalid read/write of size 4` | Kiểm tra A-bit: địa chỉ rơi vào redzone quanh khối `malloc` hoặc vùng đã `free`. |
| Dùng giá trị chưa khởi tạo | `Conditional jump or move depends on uninitialised value(s)` | Kiểm tra V-bit: cho phép copy giá trị rác đi chỗ khác, nhưng báo ngay khi bạn dùng nó để rẽ nhánh (`if`), làm địa chỉ con trỏ, hoặc truyền vào syscall (`write`). |
| Rò rỉ bộ nhớ (Memory Leaks) | `definitely lost`, `indirectly lost`, `possibly lost`, `still reachable` | Khi tiến trình thoát, Memcheck quét toàn bộ thanh ghi, stack và biến toàn cục để xem khối heap nào không còn con trỏ nào trỏ tới. |
| Giải phóng sai cặp & vùng nhớ chồng lấn | `Mismatched free() / delete / delete []`, `Source and destination overlap in memcpy` | Theo dõi hàm nào đã cấp phát khối nhớ (`malloc` vs `new` vs `new[]`) và kiểm tra đối số truyền vào hàm thư viện chuẩn. |
---
## Phân loại Memory leak của memcheck
| Phân loại | Ý nghĩa | Mức độ ưu tiên |
| --- | --- | --- |
| `definitely lost` | Không còn bất kỳ con trỏ nào trong chương trình trỏ tới khối nhớ này nữa -> Leak thật 100%. | Bắt buộc sửa ngay. |
| `indirectly lost` | Khối nhớ con được trỏ tới bởi một khối cha đã bị `definitely lost`. Sửa khối cha sẽ tự hết khối con. | Sửa theo `definitely lost`. |
| `possibly lost` | Còn con trỏ nhưng chỉ trỏ vào giữa khối nhớ (interior pointer), không phải đầu khối. | Cần kiểm tra kỹ. |
| `still reachable` | Khi chương trình kết thúc, vẫn còn biến toàn cục/static trỏ tới khối nhớ này (quên `free` trước khi thoát, không tăng dần theo request). | Thường vô hại (hay gặp ở singleton hoặc thư viện chuẩn), nhưng nên dọn sạch ở code của chính mình. |

---
## Valgrind Memcheck vs. ASan + UBSan: Khi nào dùng cái nào?
| Tiêu chí | ASan + UBSan | Valgrind (Memcheck) |
| --- | --- | --- |
| Cần biên dịch lại? | Có (`-fsanitize=address,undefined`). | Không (nhưng nên có `-g` để hiện số dòng). |
| Tốc độ chạy | Chậm ~2x -> chạy tốt cho bộ test lớn / CI nhanh. | Chậm 10x–30x -> phù hợp chạy test tập trung, ngắn gọn. |
| Bắt biến chưa khởi tạo? | Không (ASan/UBSan bỏ lọt hầu hết lỗi uninitialized read). | Rất mạnh (theo dõi V-bit từng bit + `--track-origins=yes`). |
| Bắt stack/global overflow? | Rất mạnh. | Yếu hơn ASan (Memcheck bắt heap cực tốt, nhưng không đặt redzone giữa các biến local trên stack). |
| Có chạy chung nhau được không? | TUYỆT ĐỐI KHÔNG. | Không bao giờ chạy `valgrind` lên binary đã biên dịch với `-fsanitize=address`. |

## Quy tắc thực chiến 
- Quy trình chuẩn: `Chạy ASan + UBSan` thường xuyên ở mọi commit/PR (vì nhanh và bắt tốt stack/UB). 
- Chạy thêm `Valgrind Memcheck` ở các bài test tích hợp ngắn, khi nghi ngờ lỗi `uninitialized value`, hoặc khi phải debug binary/thư viện không có mã nguồn để recompile với ASan.
- Combo cờ vàng của Valgrind: Luôn dùng `--leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1`.