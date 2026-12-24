# Dùng chung `SimulationDesk.hpp`

`Framework/SimulationDesk.hpp` chứa các hàm và kiểu trợ giúp `Desk::` cho giao diện, đo đạc và đồ thị của các bài tích hợp. Để sửa phần này cho các bài đã chuyển đổi, sửa header một lần rồi build lại các module; không dán khối định nghĩa vào mỗi file bài. Mã riêng của từng bài (công thức, trạng thái, thông số, nội dung và đăng ký) vẫn nằm trong `Simulations/<Id>.cpp`.

Bài dùng Desk khai báo:

```cpp
#include <SimulationDesk.hpp>

using namespace Lumora;
```

Bài không dùng Desk chỉ cần `#include <Lumora.hpp>` như trong [hợp đồng module](Framework.md). Header dùng lúc biên dịch, không cần chép vào thư mục Modules khi phát hành. Các trợ giúp Desk có liên kết nội bộ trong từng module; không có thư viện runtime mới, không thay đổi `LumoraModuleV1` hay yêu cầu relink host. Đây là giảm lặp **mã nguồn**; không phải cam kết giảm kích thước gói nhị phân hay thời gian build.

Trong cây mã đã tích hợp PR #1, cả 189 bài dùng header chung, gồm Ngày và đêm. Phần riêng của bài Ngày và đêm được giữ nguyên theo [PR #1](https://github.com/BelsLab/Lumora/pull/1). Tổng số dòng của các file bài và helper giảm từ 267.745 xuống 61.514 dòng (giảm 206.231 dòng), tính theo bản nguồn đã có PR #1.
