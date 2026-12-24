# Lumora 0.2.1

Trên Windows, tải Lumora-vX.Y.Z-windows-x64-setup.exe, chạy tệp và làm theo hướng dẫn để cài đặt (không cần quyền quản trị). Có thể dùng bản portable bằng cách giải nén cả thư mục vào nơi có quyền ghi rồi mở Lumora.exe. Trên Linux, giải nén tệp tar.gz, chạy chmod +x Lumora nếu cần rồi mở ./Lumora. Gói phát hành kèm LICENSE (MIT) và Resources/Licenses. Bản phát hành kèm 189 bài lớp 6–12 trong thư mục Modules.

- Chọn lớp hay môn theo thứ tự bất kỳ. Gõ không dấu để tìm theo tên. Enter mở bài đầu trang. Esc quay lại hoặc đóng ứng dụng. F11 trình chiếu.
- Bấm **+** trên thẻ mô phỏng để thêm bài vào **Bài dạy**. Dùng ↑ và ↓ để sắp xếp, bấm × để bỏ bài. Mở một bài từ danh sách rồi dùng Page Up hoặc Page Down để chuyển bài. Thứ tự được lưu trong `User/LessonPlan.txt` và dùng được khi ngoại tuyến.
- Nút vi hoặc en chuyển ngôn ngữ. Bài vừa mở và ngôn ngữ lưu trong User cạnh executable. Xóa thư mục này sẽ mất cả video đã xuất.
- Khi có bài, nút 2D/3D thay đổi góc nhìn. Giữ chuột phải để xoay trong 3D, dùng con lăn để thu phóng. R đặt lại. Space tạm dừng bài có chuyển động.
- Nút MP4 hoặc E xuất 8 giây tiếp theo của bài động, ở 1280 × 720, 30 fps, không có thanh điều khiển. Trạng thái bài tiến theo video, kể cả khi đang tạm dừng. Đợi thông báo hoàn tất. Cần FFmpeg có libx264 trong PATH để xuất, gói portable không kèm FFmpeg. Video nằm trong User.
- News! đọc bản tin đã lưu. Làm mới và Kiểm tra ngay trong Update dùng mạng theo yêu cầu. Trên Windows, khi có bản mới, nút **Cập nhật ngay** tải bộ cài và kiểm tra SHA-256 với manifest của cùng tag trước khi cài rồi mở lại ứng dụng. Nếu kiểm tra không thành công, không chạy bộ cài. Nút **Mở trang phát hành** cũng hỗ trợ cài thủ công. Trên Linux cần curl để kiểm tra trực tuyến.
- Để nâng cấp trên Windows, thoát ứng dụng rồi chạy bộ cài mới từ GitHub Releases; thư mục User được giữ lại. Với bản portable hoặc Linux, tải đúng gói, thoát ứng dụng, giải nén bản mới vào thư mục riêng rồi sao chép User nếu muốn giữ lịch sử. Không chép đè Resources mới bằng bản cũ.

## Học liệu và giao diện

- Thư viện có sẵn 189 bài lớp 6–12; chỉ chép thêm học liệu tin cậy vào Modules cạnh chương trình. Dùng DLL trên Windows và SO trên Linux. Quay về thư viện, thay bài rồi nhấn F5 hoặc Nạp lại. Chú thích trong bài có thể dùng công thức LaTeX đặt trong `$...$` hoặc `$$...$$`.
- Tab Giới thiệu ghi rõ phần mềm miễn phí, ủng hộ tuỳ tâm và có mã QR ngân hàng MBV.
- Nhấn Ctrl cộng, Ctrl trừ hoặc Ctrl và cuộn chuột để đổi tỷ lệ, Ctrl 0 để về 100%. Bấm số phần trăm cũng đưa về mặc định. Có thể chọn 80–200%. Cửa sổ nhỏ có giới hạn hiển thị để các nút vẫn nằm trong khung.
- Dùng Tab, Shift Tab và Enter cho các nút điều hướng. Nhấn / hoặc gõ tên bài để tìm; Ctrl+V dán hàng đầu có nội dung vào ô tìm kiếm. Nhấn Esc để bỏ tìm kiếm.
- Phần mở đầu luôn chạy 3,5 giây. Tùy chọn Hiệu ứng chỉ áp dụng trong ứng dụng.
- Tác giả BelsLab (Le Hung Quang Minh).
