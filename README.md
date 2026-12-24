# Lumora

**Bản mã nguồn refactor v0.2.1 đã tích hợp PR #1, #2, #3:** [thay đổi, cách build và kết quả kiểm thử](REFACTOR.md).

BelsLab (Le Hung Quang Minh)

Ứng dụng trình chiếu khoa học cho giáo viên lớp 6–12. Bản 0.2.1 cung cấp thư viện, trình diễn 2D và 3D, bản dịch, công thức LaTeX trong chú thích bài học, kênh cập nhật và thông tin ủng hộ tuỳ tâm qua mã QR MBV trong tab Giới thiệu. Bản phát hành kèm 189 bài lớp 6–12 thuộc Vật lí, Hóa học và Sinh học.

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

Chú thích `Caption` hỗ trợ công thức LaTeX đặt trong `$...$` hoặc `$$...$$`, ví dụ `$v = \omega r$` hoặc `$E = mgh + \frac{1}{2}mv^2$` (trong chuỗi C++ viết `\\omega`, `\\frac`). Không cần cài LaTeX bên ngoài; ứng dụng tự dàn công thức bằng phông Inter.

## Bản tin và phát hành

Chỉnh [Feed.ini](Resources/Feed.ini) trên nhánh main của BelsLab/Lumora. Mỗi ngày dùng một mục News.YYYY-MM-DD với Title.vi, Body.vi và bản dịch tùy chọn. Dùng phiên bản ba số như 0.2.1. Nội dung là văn bản thuần. Giới hạn 64 KiB, 32 tin, mỗi tiêu đề 180 byte và nội dung 550 byte UTF-8. Giữ tin ngắn để dễ đọc trên máy chiếu.

Quy trình phát hành tự động bằng GitHub Actions:

1. Cập nhật phiên bản trong CMakeLists.txt, kiểm tra build và CTest trên máy.
2. Tạo và đẩy tag `vX.Y.Z` (ví dụ `git tag v0.2.0 && git push origin v0.2.0`). Workflow Release build Windows x64 và Linux x86-64, chạy CTest, đóng gói portable kèm `LICENSE` và `SHA256SUMS.txt`, rồi tạo GitHub Release. Có thể chạy lại workflow Release thủ công với một tag đã tồn tại.
3. Sau khi gói tải được, cập nhật Release.Version trong Feed.ini và đẩy lên main. Bản tin cần truy cập công khai.

Mọi gói phát hành đều chứa `LICENSE` (MIT) ở thư mục gốc và `Resources/Licenses` cho thành phần bên thứ ba; workflow kiểm tra `LICENSE` trước khi đóng gói và đính kèm riêng `LICENSE` trong Release. Gói Windows có bộ cài `Lumora-vX.Y.Z-windows-x64-setup.exe` dựng bằng Inno Setup từ [Installer/Lumora.iss](Installer/Lumora.iss) và bản portable `Lumora-vX.Y.Z-windows-x64.zip`; gói Linux có dạng `Lumora-vX.Y.Z-linux-x86_64.tar.gz`.

Nút kiểm tra gọi HTTPS tới raw.githubusercontent.com/BelsLab/Lumora/main/Resources/Feed.ini bằng WinHTTP hoặc /usr/bin/curl trên Linux. Trang tải cố định là [GitHub Releases](https://github.com/BelsLab/Lumora/releases). Trên Windows, khi có bản mới, nút **Cập nhật ngay** tải manifest SHA256SUMS.txt và bộ cài từ cùng tag trên GitHub Releases chính thức, đối chiếu SHA-256 trước khi chạy bộ cài và kiểm lại ngay trước khi khởi chạy. Chỉ khi khớp mới cài im lặng và mở lại ứng dụng. Nếu tải hoặc xác thực thất bại, ứng dụng giữ nguyên phiên bản hiện tại. **Mở trang phát hành** vẫn hỗ trợ cài thủ công trên cả hai nền tảng. Checksum cùng repo không phải chữ ký nhà phát hành. Xem [chính sách bảo mật](SECURITY.md). Khi mất mạng, ứng dụng giữ bản đọc thành công gần nhất. Có thể chép Feed.ini vào User để cập nhật dữ liệu từ USB khi ứng dụng đã đóng.

## Cấu trúc

| Thư mục | Nội dung |
|---|---|
| App | Cửa sổ, danh mục, điều khiển, vẽ, MP4 và nguồn tin |
| Framework | API bài học, cấu hình, kiểm tra registry và phiên bản |
| Installer | Kịch bản bộ cài Inno Setup cho Windows |
| Resources | Phông chữ, atlas icon, ngôn ngữ, bản tin và giấy phép |
| Simulations | Một translation unit cho mỗi bài |
| Tests | Kiểm thử ngoại tuyến với CTest |
| ThirdParty | SDK raylib gốc cho các toolchain hỗ trợ |

## Giấy phép

Mã Lumora dùng [MIT](LICENSE). Các SDK, phông chữ và biểu tượng có [giấy phép riêng](ThirdParty/README.md).
