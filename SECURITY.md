# Báo lỗi bảo mật

Gửi báo cáo riêng cho người duy trì qua GitHub Security Advisories nếu repo đã bật tính năng này. Không đăng thông tin nhạy cảm trong issue công khai.

## Cập nhật ứng dụng

Trên Windows, chỉ khi người dùng bấm **Cập nhật ngay**, ứng dụng tải `SHA256SUMS.txt` và bộ cài từ tag mới của [BelsLab/Lumora](https://github.com/BelsLab/Lumora/releases) qua HTTPS với giới hạn kích thước và host redirect cho phép. Bản tin chỉ thông báo phiên bản, không chỉ định URL, checksum hoặc lệnh chạy. Bản dựng này yêu cầu đúng một checksum SHA-256 hợp lệ cho đúng tên bộ cài, kiểm tra kích thước, đối chiếu SHA-256 bằng Windows CNG và xác minh lại tệp ngay trước khi thực thi, giữ handle chống ghi/thay thế trong lúc tạo process. Thiếu checksum, sai định dạng, sai nội dung hoặc lỗi tải/xác thực thì không cài. Giữ bản cài hiện tại. Chính sách này không thay đổi các binary 0.2.1 đã phát hành.

Tải đúng gói theo hệ điều hành và tag từ repo bạn tin cậy. So sánh SHA-256 của tệp với dòng tương ứng trong `SHA256SUMS.txt` của **cùng bản phát hành** (ví dụ `Get-FileHash -Algorithm SHA256` trên Windows, `sha256sum` trên Linux). Không chạy nếu hai giá trị khác nhau. Checksum ở cùng nơi phát hành giúp phát hiện tệp hỏng, **không** phải chữ ký độc lập của nhà phát hành. Ở trường, chỉ cài gói đã được quản trị viên duyệt. Nếu đang dùng bản đã chỉnh sửa, chuyển sang binary từ upstream có thể làm mất những thay đổi cục bộ.

## Module và chương trình ngoài

Một bài học DLL/SO là **chương trình native**, chạy với quyền của người dùng. Mở ứng dụng, dùng `--catalog` hoặc nhấn F5 có thể chạy mã khởi tạo của mọi thư viện được nạp trong `Modules` trước khi kiểm tra ABI. Không dùng lệnh quét như một cách “kiểm tra an toàn” tệp chưa rõ nguồn gốc. Không mở một thư mục ứng dụng do người khác có quyền thay đổi. Dùng bộ module chính thức hoặc đã được xét duyệt, cấp quyền ghi thư mục cho người quản lý bộ cài thay vì mọi tài khoản học sinh.

Kiểm tra ABI chỉ bảo đảm tương thích ở mức giao diện; nó không xác minh tác giả hoặc cô lập mã. DLL Windows giới hạn việc tìm phụ thuộc bổ sung trong System32; trên Linux cờ `RTLD_LOCAL` giới hạn phạm vi symbol, không giới hạn quyền tiến trình. Công cụ FFmpeg gọi để xuất video cũng chạy với quyền người dùng: chỉ cài từ nguồn tin cậy và kiểm soát PATH.
