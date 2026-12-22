# Lumora 0.2.0

Giải nén cả thư mục vào nơi có quyền ghi. Mở Lumora.exe trên Windows hoặc ./Lumora trên Linux. Người dùng Linux có thể cần chạy chmod +x Lumora sau khi giải nén. Gói phát hành kèm LICENSE (MIT) và Resources/Licenses. Bản phát hành kèm 10 bài lớp 10 trong thư mục Modules.

- Chọn lớp hay môn theo thứ tự bất kỳ. Gõ không dấu để tìm theo tên. Enter mở bài đầu trang. Esc quay lại hoặc đóng ứng dụng. F11 trình chiếu.
- Nút vi hoặc en chuyển ngôn ngữ. Bài vừa mở và ngôn ngữ lưu trong User cạnh executable. Xóa thư mục này sẽ mất cả video đã xuất.
- Khi có bài, nút 2D/3D thay đổi góc nhìn. Giữ chuột phải để xoay trong 3D, dùng con lăn để thu phóng. R đặt lại. Space tạm dừng bài có chuyển động.
- Nút MP4 hoặc E xuất 8 giây tiếp theo của bài động, ở 1280 × 720, 30 fps, không có thanh điều khiển. Trạng thái bài tiến theo video, kể cả khi đang tạm dừng. Đợi thông báo hoàn tất. Cần FFmpeg có libx264 trong PATH để xuất, gói portable không kèm FFmpeg. Video nằm trong User.
- News! đọc bản tin đã lưu. Làm mới và Kiểm tra ngay trong Update dùng mạng theo yêu cầu. Trên Linux cần curl để kiểm tra trực tuyến.
- Để nâng cấp, tải đúng gói từ GitHub Releases, thoát ứng dụng, giải nén bản mới vào thư mục riêng rồi sao chép User nếu muốn giữ lịch sử. Không chép đè Resources mới bằng bản cũ.

## Học liệu và giao diện

- Thư viện có sẵn 10 bài lớp 10; chỉ chép thêm học liệu tin cậy vào Modules cạnh chương trình. Dùng DLL trên Windows và SO trên Linux. Quay về thư viện, thay bài rồi nhấn F5 hoặc Nạp lại. Chú thích trong bài có thể dùng công thức LaTeX đặt trong `$...$` hoặc `$$...$$`.
- Nhấn Ctrl cộng, Ctrl trừ hoặc Ctrl và cuộn chuột để đổi tỷ lệ, Ctrl 0 để về 100%. Bấm số phần trăm cũng đưa về mặc định. Có thể chọn 80–200%. Cửa sổ nhỏ có giới hạn hiển thị để các nút vẫn nằm trong khung.
- Dùng Tab, Shift Tab và Enter cho các nút điều hướng. Nhấn / hoặc gõ tên bài để tìm. Nhấn Esc để bỏ tìm kiếm.
- Phần mở đầu luôn chạy 3,5 giây. Tùy chọn Hiệu ứng chỉ áp dụng trong ứng dụng.
- Tác giả BelsLab (Le Hung Quang Minh).
