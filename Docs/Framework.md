# Hợp đồng bài học

Một bài là một file trong Simulations. Không thêm main, không gọi raylib trực tiếp. Dùng tên PascalCase duy nhất, namespace ẩn danh cho kiểu và hàm cục bộ. Mẫu dưới đây chỉ minh họa chữ ký.

```cpp
#include <Lumora.hpp>
using namespace Lumora;

namespace {
struct LessonName final : Simulation {
    void Draw(Graphics&) const override {}
};
}
RegisterSimulation(LessonName, Physics, 7, "Tên bài");
```

- Subject nhận Physics, Chemistry hoặc Biology. Lớp từ 6 đến 10. ID General dành cho giao diện. Mỗi file đăng ký đúng một lần.
- Chỉ Draw bắt buộc. Khai báo Controls(UI&) để sửa tham số. Update(double dt) dành cho chuyển động, dt bằng 1/120 giây, tối đa 8 bước mỗi khung hình thông thường. Bỏ phần thời gian vượt ngưỡng khi máy chậm.
- Thứ tự mỗi frame là Controls, Update nếu cần rồi Draw. Controls vẫn hoạt động khi tạm dừng. Khi xuất MP4, chỉ Draw và Update chạy. Đặt logic thời gian trong Update. Giữ Draw chỉ đọc.
- Khai báo static constexpr Camera camera{View::Orbit, {0,0,0}, 6} để mở ở chế độ 3D. Mặc định Flat với chiều cao 6 đơn vị. Cả hai dùng chiếu trực giao. Flat nhìn dọc trục Z, ẩn độ sâu. X sang phải, Y lên trên. Để chừa hai thanh công cụ, đặt nội dung chính trong khoảng 70% chiều cao giữa vùng nhìn.
- Dùng Line, Arrow, Sphere, Box, Cylinder, Triangle, Polyline để dựng hình. Caption và Number hiển thị chữ sau hình. Khung nhìn 3D dùng các primitive màu phẳng. Các hình chiếu suy biến khi nhìn trùng trục cần bài tự xử lý.
- Slider, Button, Choice, Toggle, Readout dùng thứ tự gọi để bố trí từng nhóm ba mục. DragXY nhận điểm trên mặt phẳng z cố định, giới hạn low và high. Mỗi control cần khóa ổn định, duy nhất và khác rỗng. Tránh cập nhật trạng thái trong khi đọc nhãn.
- Tr("Mass","Khối lượng") tra khóa Mass trong section mang ID bài của Resources/Languages/en.ini khi chọn tiếng Anh. Name là tên bài. Thiếu khóa sẽ dùng chữ nhúng. Tên file ngôn ngữ chỉ dùng chữ ASCII và dấu gạch nối, tối đa năm ký tự. Phông mặc định ưu tiên tiếng Việt và tiếng Anh.
- Registry chỉ lưu metadata và factory. Chỉ bài đang mở có instance. Reset hoặc thoát bài hủy instance. Đặt buffer lớn trong container RAII có giới hạn. Giới hạn sizeof mỗi kiểu là 1 MiB, không tính cấp phát gián tiếp. Không giữ tham chiếu UI, Graphics hay view tới bộ nhớ đã hết hạn. Không dùng tài nguyên có vòng đời tĩnh trong bài.
- Các bài chạy cùng process. Chỉ build mã đã review. Không có sandbox cho bài, không quét DLL và không chạy mã từ feed. Việc thêm file cần build lại. Ngôn ngữ và tin tức là dữ liệu có thể thay độc lập.
