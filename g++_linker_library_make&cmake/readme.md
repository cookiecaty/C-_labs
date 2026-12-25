25/12/2026 19:07 Đêm noel 2026

Khi run một file c++ để nó chạy thì file đã đi qua 3 bước:
Đầu tiên là quá trình preprecessing (tiền xử lí)
    Ở quá trình này file có include hay define gì thì nó sẽ thay thế vào file mà mình biên dịch file mình biên dịch là cái file mình: g++ -E main.cpp -o main.i là cái file main đó nó sẽ tạo file mới có đuôi .i và -E là tiền xử lí

    Ở đây mình phát hiện là #include không chỉ thay thế lấy hết nội dung thư viện được include bên trong để dán vào mà còn thật sự đệ quy ( ở đây mình không biết gọi gì ngoài từ đệ quy=)) kiểu như là nếu bên trong còn define hay include thì nó vẫn tiếp tục thay đến khi nào không thay thì thôi)

    Đây là ví dụ:

    file main.cpp 

    #include <iostream>
    #include <cstdio>
    #include "tong.cpp"

    int main() {
        sayHello();
        return 0;
    }

    file tong.cpp

    #include "tong2.cpp"

    file tong2.cpp
    void sayHello() {
        printf("Hello");
    }

    thì nó in ra Hello sau khi biên dịch vậy chứng tỏ nó có đệ quy và xử lí chèn vô
    cứ sài lệnh g++ -E main.cpp -o main.i rồi vào file main.i tìm hàm SayHello là thấy nó được thay vào 

Tiếp theo là quá trình Compilation (Biên dịch) 
    Quá trình này kiểm tra cú pháp mặc định tối ưu code là theo (-O0) ở đây O0 kiểu như là (làm theo yêu cầu) có gì trong quá trình tiền xử lí thì biên dịch ra y chang vậy. Còn (-O2, -O3) là tối ưu cái này hồi xưa mấy bạn cp cứ gõ pragma O2, O3, lz, popcnt,... gì đó lúc đó mình cũng chả hiểu là cái gì nhưng giờ mình hiểu là nó sẽ biên dịch lại file tiền xử lí nhưng mà rút gọn cú pháp hơn, hay khai báo biến a = 3, biến c = 2, biến b = a + c thì quá trình biên dịch này nó cho c hẵng = 5 luôn.

    lệnh g++ -S main.i -o main.s (mặc định biên dịch dưới -O0)
    Với ví dụ 
    #include <cstdio>
    int main() {
        int a = 3999, b = 40002, c = a + b;
        printf("%d", c);
    }
    biên dịch xong mình thấy trong file main.s thì có thấy dòng khởi tạo biến 
    movl	$3999, -12(%rbp)
	movl	$40002, -8(%rbp)

    lệnh: g++ -S -O3 main.i -o main.s (biên dịch dưới -03)

    biên dịch xong mình không thấy hai hàm trên đâu cả mà thấy hẳng
    movl    $44001, %esi
    còn biên dịch -O0 thì không thấy cả giá trị 44001 luôn

Tiếp theo là quá trình Assembly (Hợp dịch):
    Quá trình này sau khi biên dịch chuyển thì biến đổi assembly thành mã máy 0 1

Tiếp theo là quá trình linking (liên kết):
    Cái quá trình này sinh ra để tối ưu tốc độ biên dịch (hay còn có chức năng gì đó thì mình cũng chưa biết nữa)
    Vậy tối ưu như thế nào, bình thường khi mà mình code xong một file cpp tích hợp thư viện các kiểu thì khi tiền xử lí nó sẽ thay include, define vào. Vấn đề ở đây là gì ? Nếu mình code một file có kết nối cả trăm thư viện đi thì khi thay đổi một cái gì đó nhỏ xíu ở thư viện nào đó, thì mình phải biên dịch lại tất cả.
    Để mà không mất nhiều thời gian biên dịch lại một file chứa toàn bộ thư viện thì người ta đặt ra câu hỏi là: làm sao để khi thay đổi một file thì chỉ cần biên dịch lại file đó mà không phải biên dịch lại tất cả (cái này mình tự thêm vào chứ người ta có suy nghĩ thế không thì mình không biết=)) ) . Để giải quyết điều này thì suy nghĩ là sẽ tạo ra một tiến trình. Ở tiến trình đó xử lí việc nhận các hàm từ file không chèn hàm vào code tiền xử lí. Nên việc thay đổi code trong file thư viện được link sẽ không phải biên dịch lại.
    C++ code thực hiện từ trên xuống dưới khi đọc hàm từ thư viện được link không qua #include thì nó vẫn chưa nhận được hàm đó, nên cần một lời gọi hàm ví dụ 
    Sayhello(); 
    để là nền của hàm. Do vậy các file header thường chứa lời gọi hàm chủ yếu để đỡ rối khi file thư viện của cả đống hàm
    