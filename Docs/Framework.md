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

- Subject nhận Physics, Chemistry hoặc Biology. Lớp từ 6 đến 12. ID General dành cho giao diện. Mỗi file đăng ký đúng một lần.
- Chỉ Draw bắt buộc. Khai báo Controls(UI&) để sửa tham số. Update(double dt) dành cho chuyển động, dt bằng 1/120 giây, tối đa 8 bước mỗi khung hình thông thường. Bỏ phần thời gian vượt ngưỡng khi máy chậm.
- Thứ tự mỗi frame là Controls, Update nếu cần rồi Draw. Controls vẫn hoạt động khi tạm dừng. Khi xuất MP4, chỉ Draw và Update chạy. Đặt logic thời gian trong Update. Giữ Draw chỉ đọc.
- Khai báo static constexpr Camera camera{View::Orbit, {0,0,0}, 6} để mở ở chế độ 3D. Mặc định Flat với chiều cao 6 đơn vị. Cả hai dùng chiếu trực giao. Flat nhìn dọc trục Z, ẩn độ sâu. X sang phải, Y lên trên. Để chừa hai thanh công cụ, đặt nội dung chính trong khoảng 70% chiều cao giữa vùng nhìn.
- Dùng Line, Arrow, Sphere, Box, Cylinder, Triangle, Polyline để dựng hình. Caption và Number hiển thị chữ sau hình. Caption nhận văn bản thuần hoặc công thức LaTeX đặt trong `$...$` (cùng dòng) hoặc `$$...$$`, ví dụ `$v = \omega r$`, `$\frac{1}{2}mv^2$`, `$\vec{F} = m\vec{a}$`, `$\sqrt{x^2 + y^2}$`, `$90^\circ$`, `$\text{hằng số}$` (trong chuỗi C++ viết `\\omega`, `\\frac`, `\\vec`). Hỗ trợ phân số, căn, chỉ số trên/dưới, chữ Hy Lạp, vectơ, dấu, ngoặc co giãn, hàm lượng giác và các toán tử thường gặp; không cần cài LaTeX bên ngoài. Khung nhìn 3D dùng các primitive màu phẳng. Các hình chiếu suy biến khi nhìn trùng trục cần bài tự xử lý.
- Slider, Button, Choice, Toggle, Readout dùng thứ tự gọi để bố trí từng nhóm ba mục. DragXY nhận điểm trên mặt phẳng z cố định, giới hạn low và high. Mỗi control cần khóa ổn định, duy nhất và khác rỗng. Tránh cập nhật trạng thái trong khi đọc nhãn.
- Tr("Mass","Khối lượng") tra khóa Mass trong section mang ID bài của Resources/Languages/en.ini khi chọn tiếng Anh. Name là tên bài. Thiếu khóa sẽ dùng chữ nhúng. Tên file ngôn ngữ chỉ dùng chữ ASCII và dấu gạch nối, tối đa năm ký tự. Phông mặc định ưu tiên tiếng Việt và tiếng Anh.
- Giới hạn sizeof trực tiếp là 1 MiB cho mỗi bài. Bộ nhớ cấp phát gián tiếp không được tính. Không giữ tham chiếu tới UI, Graphics, các view hay callback sau khi hàm trả về.

## Build và cập nhật riêng

Tên file và tên struct bắt buộc khớp, ví dụ LessonName.cpp và LessonName. Chạy từ thư mục dự án sau khi thêm file.

```sh
cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --config Release --target Lesson_LessonName
```

Kết quả ở Build/Run/Release/Modules. CMake tạo LessonName.dll trên Windows x64 và LessonName.so trên Linux x86-64. Module tự chứa logic bài, không liên kết raylib. Dùng cùng bản header Lumora.hpp và cùng nền tảng với ứng dụng. Đóng bài về Thư viện, thay file, nhấn F5. Khi xóa bài, xóa cả file đã biên dịch trong Modules. Dùng thư mục đích sạch khi phát hành.

## ABI v1

RegisterSimulation xuất hàm C LumoraModuleV1. Giao diện truyền dữ liệu theo từng lệnh, gồm con số, con trỏ có độ dài và callback đồng bộ. Kiểu chuỗi STL, vtable và bộ cấp phát riêng của thư viện chỉ được dùng trong cùng phía. Mỗi thư viện tự tạo và hủy instance. Mã lỗi được chuyển về host nếu có ngoại lệ C++ trong callback. Khi thay đổi layout hoặc ý nghĩa lệnh, tăng ABI và đổi tên symbol.

Khi mở ứng dụng hoặc nhấn F5, host nạp tạm mỗi thư viện để đọc mô tả, sao chép dữ liệu rồi đóng handle. Khi chọn bài, host nạp lại thư viện, giữ handle đến khi hủy instance. Trên Windows cần trở về Thư viện trước khi ghi đè DLL. Trên Linux không ghi đè inode đang sử dụng. Thay file bằng đổi tên sau khi đóng bài.

Đây là mã native chạy trong process. Việc quét thư viện có thể chạy mã khởi tạo trước khi kiểm tra phiên bản. Chỉ dùng module chính thức hoặc đã được người quản lý bộ cài xét duyệt. Đặc biệt, `--catalog` không phải công cụ thẩm định tệp lạ: việc liệt kê cũng phải nạp thư viện. Giữ thư mục `Modules` ngoài quyền ghi của tài khoản không được phép cài bài. Xem [chính sách bảo mật](../SECURITY.md). Không có môi trường cô lập, xác minh chữ ký hay cơ chế tự tải module. Thư viện sai định dạng thông thường được bỏ qua, nhưng lỗi bộ nhớ trong module có thể làm ứng dụng dừng.
