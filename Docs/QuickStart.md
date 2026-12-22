# Lumora 0.2.0

Giải nén cả thư mục vào nơi có quyền ghi. Mở Lumora.exe trên Windows hoặc ./Lumora trên Linux. Người dùng Linux có thể cần chạy chmod +x Lumora sau khi giải nén. Bản nền chưa kèm mô phỏng.

- Chọn lớp hay môn theo thứ tự bất kỳ. Gõ không dấu để tìm theo tên. Enter mở bài đầu trang. Esc quay lại hoặc đóng ứng dụng. F11 trình chiếu.
- Nút vi hoặc en chuyển ngôn ngữ. Bài vừa mở và ngôn ngữ lưu trong User cạnh executable. Xóa thư mục này sẽ mất cả video đã xuất.
- Khi có bài, nút 2D/3D thay đổi góc nhìn. Giữ chuột phải để xoay trong 3D, dùng con lăn để thu phóng. R đặt lại. Space tạm dừng bài có chuyển động.
- Nút MP4 hoặc E xuất 8 giây tiếp theo của bài động, ở 1280 × 720, 30 fps, không có thanh điều khiển. Trạng thái bài tiến theo video, kể cả khi đang tạm dừng. Đợi thông báo hoàn tất. Cần FFmpeg có libx264 trong PATH để xuất, gói portable không kèm FFmpeg. Video nằm trong User.
- News! đọc bản tin đã lưu. Làm mới và Kiểm tra ngay trong Update dùng mạng theo yêu cầu. Trên Linux cần curl để kiểm tra trực tuyến.
- Để nâng cấp, tải đúng gói từ GitHub Releases, thoát ứng dụng, giải nén bản mới vào thư mục riêng rồi sao chép User nếu muốn giữ lịch sử. Không chép đè Resources mới bằng bản cũ.

## Học liệu và giao diện

- Thư viện ban đầu trống. Chỉ chép học liệu tin cậy vào Modules cạnh chương trình. Dùng DLL trên Windows và SO trên Linux. Quay về thư viện, thay bài rồi nhấn F5 hoặc Nạp lại.
- Nhấn Ctrl cộng, Ctrl trừ hoặc Ctrl và cuộn chuột để đổi tỷ lệ, Ctrl 0 để về 100%. Bấm số phần trăm cũng đưa về mặc định. Có thể chọn 80–200%. Cửa sổ nhỏ có giới hạn hiển thị để các nút vẫn nằm trong khung.
- Dùng Tab, Shift Tab và Enter cho các nút điều hướng. Nhấn / hoặc gõ tên bài để tìm. Nhấn Esc để bỏ tìm kiếm.
- Nhấp chuột hoặc bấm phím bất kỳ để bỏ qua phần mở đầu. Tắt Hiệu ứng trong thanh bên để ghi nhớ qua lần mở sau. Tham số --no-splash chỉ bỏ qua lần này.
- Tác giả BelsLab (Le Hung Quang Minh).
