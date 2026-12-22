# Báo lỗi bảo mật

Gửi báo cáo riêng cho người duy trì qua GitHub Security Advisories nếu repo đã bật tính năng này. Không đăng thông tin nhạy cảm trong issue công khai.

Tệp C++ của bài học và chương trình FFmpeg chạy với quyền người dùng. Chỉ biên dịch mã đã xem xét và dùng FFmpeg từ nguồn tin cậy. Cập nhật ứng dụng được cài thủ công. Không coi bản tin là bằng chứng xác thực gói tải.

Việc mở ứng dụng, dùng --catalog hoặc nhấn F5 có thể thực thi mã khởi tạo của mọi thư viện trong Modules. Không đặt Modules trong thư mục dùng chung cho phép người khác ghi. Kiểm tra ABI không xác thực nguồn gốc. DLL Windows chỉ tìm phụ thuộc bổ sung trong System32. Trên Linux, các module được nạp bằng RTLD_LOCAL. Không có quyền hạn tách biệt cho module.
