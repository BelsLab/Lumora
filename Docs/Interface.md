# Giao diện 0.2

## Chữ và kích thước

Bản 0.1 lấy một font 54 px thu về nhiều cỡ bằng lọc song tuyến. Bản này tạo atlas Inter theo pixel đích và độ đậm. Vị trí chữ được làm tròn tới pixel. Atlas chữ được giải phóng khi vượt ngân sách số cỡ. Icon dùng mipmap riêng.

Trên Windows, ứng dụng yêu cầu Per-Monitor V2 trước khi tạo cửa sổ. Hệ số vẽ dựa trên DPI của màn hình và lựa chọn 80–200% của người dùng. Giới hạn cuối cùng giữ vùng làm việc tối thiểu 612 × 426 đơn vị. Con số trên thanh công cụ là mức được yêu cầu. Khi thu hẹp, thanh bên thu gọn, bộ lọc tách hàng và lưới bài đổi số cột. Khi quay MP4, khung hình 1280 × 720 tách khỏi mức zoom của cửa sổ.

## Chuyển động

Ba dải cong được tính theo thời gian, nội suy từ sóng sang đường Bézier tạo chữ L. App bắt đầu với cửa sổ không khung, yêu cầu alpha từng pixel rồi dùng lại cửa sổ để mở thư viện. Nơi không hỗ trợ compositor sẽ thấy nền tối. Phần mở đầu luôn chạy 3,5 giây. Tùy chọn giảm chuyển động cũng bỏ hiệu ứng chuyển mục, hover và chuyển động quỹ đạo khi thư viện trống.

## Tiêu chí thử trên máy thật

- Trên Windows 10/11, di chuyển giữa hai màn hình khác DPI, kiểm tra chữ tiếng Việt, vùng bấm và chuyển sang F11.
- Thử 1024 × 768, 1280 × 720, 1920 × 1080 và 4K. Tăng cỡ chữ, kiểm tra phím Tab và đọc từ hàng ghế cuối.
- Kiểm tra màn mở đầu trên desktop sáng và tối. Thử khi compositor tắt. Kiểm tra máy GPU tích hợp, khi không có mạng và khi thư mục cài đặt chỉ đọc.
- Thử học liệu tương thích rồi thay bằng phiên bản mới khi đã thoát bài. Kiểm tra Ctrl 0, F5 và Esc.
- WCAG 2.2 là mốc tham khảo cho tương phản và vùng bấm. Bản desktop tự vẽ chưa có lớp Windows UI Automation cho trình đọc màn hình. Chưa chứng nhận khả năng tiếp cận.

## Tài liệu tham khảo

- [Microsoft • High DPI desktop application development](https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows)
- [Microsoft • Timing and easing](https://learn.microsoft.com/en-us/windows/apps/design/motion/timing-and-easing)
- [GLFW • Window transparency](https://www.glfw.org/docs/latest/window_guide.html#window_transparency)
- [W3C • WCAG 2.2](https://www.w3.org/TR/WCAG22/)
- [Microsoft • LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)
