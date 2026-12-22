# Lumora

BelsLab (Le Hung Quang Minh)

Ứng dụng trình chiếu khoa học cho giáo viên lớp 6–10. Bản 0.2.0 cung cấp thư viện, trình diễn 2D và 3D, bản dịch và kênh cập nhật. Thư mục bài học ban đầu trống.

![Thư viện Lumora](Docs/Library.png)

## Build

Cần CMake 3.22 trở lên, trình biên dịch C++20 và công cụ build trên Windows x64 hoặc Linux x86-64. Bộ SDK raylib 5.5 nằm sẵn trong repo. CMake kiểm tra SHA-256 của đúng gói cho toolchain đang dùng trước khi giải nén. Không tải dependency khi build.

```sh
cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --config Release --parallel
ctest --test-dir Build -C Release --output-on-failure
cmake --install Build --config Release --prefix Dist
```

Dùng Visual Studio 2022 x64, MinGW-w64 hoặc GCC trên Linux. Chạy từ Dist. Giữ Resources cạnh executable. Trên Linux cần bộ thư viện desktop X11 và OpenGL tương thích raylib. Xem [hướng dẫn dùng](Docs/QuickStart.md).

## Thêm một bài

Tạo một file PascalCase trong Simulations. Mỗi file tạo một DLL hoặc SO riêng. Chép vào Modules và nhấn F5 trong Thư viện. Xem [hợp đồng API](Docs/Framework.md), [header](Framework/Lumora.hpp) và [thiết kế giao diện](Docs/Interface.md). Lệnh Lumora --catalog kiểm tra nạp module mà không mở giao diện.

## Bản tin và phát hành

Chỉnh [Feed.ini](Resources/Feed.ini) trên nhánh main của BelsLab/Lumora. Mỗi ngày dùng một mục News.YYYY-MM-DD với Title.vi, Body.vi và bản dịch tùy chọn. Dùng phiên bản ba số như 0.2.0. Nội dung là văn bản thuần. Giới hạn 64 KiB, 32 tin, mỗi tiêu đề 180 byte và nội dung 550 byte UTF-8. Giữ tin ngắn để dễ đọc trên máy chiếu.

1. Cập nhật phiên bản trong CMakeLists.txt và kiểm tra hai gói portable.
2. Tạo GitHub Release với tag vX.Y.Z, đính kèm các gói đã kiểm tra.
3. Sau khi gói tải được, cập nhật Release.Version trong Feed.ini và đẩy lên main. Bản tin cần truy cập công khai.

Nút kiểm tra gọi HTTPS tới raw.githubusercontent.com/BelsLab/Lumora/main/Resources/Feed.ini bằng WinHTTP hoặc /usr/bin/curl trên Linux. Trang tải cố định là [GitHub Releases](https://github.com/BelsLab/Lumora/releases). Feed không chỉ định lệnh hoặc URL tải. Khi mất mạng, ứng dụng giữ bản đọc thành công gần nhất. Có thể chép Feed.ini vào User để cập nhật dữ liệu từ USB khi ứng dụng đã đóng.

## Cấu trúc

| Thư mục | Nội dung |
|---|---|
| App | Cửa sổ, danh mục, điều khiển, vẽ, MP4 và nguồn tin |
| Framework | API bài học, cấu hình, kiểm tra registry và phiên bản |
| Resources | Phông chữ, atlas icon, ngôn ngữ, bản tin và giấy phép |
| Simulations | Một translation unit cho mỗi bài |
| Tests | Kiểm thử ngoại tuyến với CTest |
| ThirdParty | SDK raylib gốc cho các toolchain hỗ trợ |

## Giấy phép

Mã Lumora dùng [MIT](LICENSE). Các SDK, phông chữ và biểu tượng có [giấy phép riêng](ThirdParty/README.md).
