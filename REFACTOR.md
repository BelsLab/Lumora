# Lumora v0.2.1 · refactor + PR #1, #2, #3

Đây là **mã nguồn tích hợp độc lập**, chưa phải GitHub Release chính thức hay bộ cài dựng sẵn. Gốc là [v0.2.1, `275e3b6`](https://github.com/BelsLab/Lumora/commit/275e3b6872e07b48d55dd01f1495db513a1f4766) và bản ZIP refactor đã giao trước (SHA-256 `a0b1dfcc6e841fedd115b6dd813fd24c844a7c08f3a87337e6f8cfb5582b47b6`). Tệp nguồn và các SDK giữ nguyên giấy phép. Không push, không thay đổi GitHub upstream; các thiết lập và bản ghi người dùng không nằm trong ZIP.

## Bắt đầu

Giải nén, mở terminal tại thư mục có `CMakeLists.txt`. Cần CMake 3.22+ và toolchain C++20. Trên Windows dùng Developer PowerShell cho Visual Studio 2022 x64 (thêm `-A x64` khi dùng Visual Studio generator). Trên Linux x86-64 dùng GCC.

```sh
cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --config Release --parallel
ctest --test-dir Build -C Release --output-on-failure
cmake --install Build --config Release --prefix Dist
python -B Tools/check_release_catalog.py Simulations Dist
python -B -m unittest discover -s Tools -p "test_*.py"
```

Nếu hệ thống dùng tên `python3`, thay `python` bằng `python3`. Mở `Dist/Lumora.exe` hoặc `Dist/Lumora` với tài nguyên và thư mục `Modules` bên cạnh. Linux cần X11/OpenGL hoạt động để dùng GUI. FFmpeg với libx264 chỉ cần khi xuất MP4.

## Tích hợp ba PR

Ngày kiểm tra: 24/12/2026. Ba PR của **[@caot60002](https://github.com/caot60002)** được merge bằng commit gốc vào cây refactor; các head truy xuất từ GitHub trùng với bản đã nghiên cứu. Xung đột PR #2/#3 chỉ ở nhóm phương thức chèn tại cùng vị trí trong `App/Library.hpp`: giữ cả hai nhóm chức năng, rồi gia cố các ca biên và kiểm thử.

| PR | Commit được nhập | Chức năng |
| --- | --- | --- |
| [#1](https://github.com/BelsLab/Lumora/pull/1) | `9fcbfec44e5539d89d3a926499fb3c5d4f13fa77` | Giữ giờ mô phỏng Ngày và đêm khi đổi tốc độ; tốc độ 0 giữ nguyên góc, thời gian qua nửa đêm. |
| [#2](https://github.com/BelsLab/Lumora/pull/2) | `63f4c3297a1abd6f9ca78235fe1e86c178d12f24` | Ctrl+V vào tìm kiếm theo tên bài; giới hạn 72 byte, chỉ hàng đầu có nội dung. |
| [#3](https://github.com/BelsLab/Lumora/pull/3) | `674f59a144d8e079295e5064a0850e9757c679c6` | Danh sách **Bài dạy** ngoại tuyến, thêm/xóa/sắp xếp, mở bài đầu, Page Up/Down hoặc ↑/↓ chuyển bài. |

Phần merge được kiểm chứng ancestry chứa cả ba SHA. ZIP là export sạch của cây mã nguồn cuối cùng, không chứa lịch sử Git. Tác giả PR được giữ trong lịch sử Git cục bộ và ghi rõ tại đây.

### Cải thiện sau merge

- Migrate nốt DayNight tới header Desk, giữ nguyên đoạn riêng đã được PR #1 sửa. Tất cả 189/189 bài dùng chung header. Tổng dòng Simulations + header còn 61.514 so với 267.745; giảm ròng **206.231 dòng**, không cắt nội dung bài.
- Clipboard giữ thao tác Ctrl+V, bỏ các chuỗi UTF-8 sai chuẩn/ký tự điều khiển, không tách đôi codepoint khi đầy 72 byte; tab chuyển thành dấu cách. Không đọc clipboard ngoài thao tác paste.
- LessonPlan lọc ID sai, xử lý BOM/CRLF và trùng ID, giữ thứ tự và bài thiếu có ID hợp lệ; không ghi đè file quá lớn hoặc đổi danh sách trong bộ nhớ khi ghi thất bại. Dữ liệu `User/LessonPlan.txt` và lịch sử nằm cục bộ, không gửi qua mạng. Điều hướng bỏ qua module không có mặt, ngăn Enter trên điều hướng kích hoạt bài ngoài ý muốn, clamp trang/focus khi xóa/di chuyển. Tests dùng đúng hàm điều hướng của ứng dụng.
- Tên nút Bài dạy bằng tiếng Anh đủ và gọn; giữ tên 189 bài, 87 nhãn dùng chung và 3.289 mục dịch riêng. Phần caption động, giải thích chưa dịch hết vẫn fallback tiếng Việt. Xem [Docs/Localization.md](Docs/Localization.md).

## Giữ **Cập nhật ngay** trên Windows

Theo yêu cầu, **không bỏ tính năng tự tải và tự chạy bộ cài**. Sau khi người dùng bấm nút **Cập nhật ngay**, host:

1. Kiểm tra phiên bản mới hơn phiên bản hiện tại, tạo URL tag hợp lệ cố định tới repo GitHub BelsLab/Lumora; tải manifest `SHA256SUMS.txt` giới hạn 64 KiB.
2. Đọc đúng một SHA-256 tương ứng chính xác tên `Lumora-vX.Y.Z-windows-x64-setup.exe`. Từ chối digest sai định dạng, đường dẫn bất hợp lệ, tên sai hoặc trùng mục.
3. Tải installer theo cùng tag qua TLS, chỉ đi theo redirect HTTPS tới host asset chính thức được phép, giới hạn 512 MiB. Tệp tạm ngẫu nhiên tạo riêng, kiểm tra kích thước, magic MZ và SHA-256 dùng BCrypt của Windows.
4. Trước khi chạy, mở file chia sẻ chỉ đọc, kiểm tra lại SHA-256/kích thước và không cho ghi/xóa đồng thời. Chỉ khi hợp lệ mới khởi chạy installer với các tham số cài đặt và mở lại ứng dụng như luồng cũ. Nếu thất bại, giữ ứng dụng hiện tại, báo lỗi; vẫn có nút Mở trang phát hành.

**Giới hạn xác thực:** manifest và installer cùng đến từ GitHub Releases chính thức qua TLS; checksum xác minh tính toàn vẹn, không phải chứng thực publisher độc lập. Không có khóa ký phát hành giả định. Nếu tài khoản phát hành/nguồn được tin cậy bị xâm phạm, checksum cùng nguồn không tự bảo vệ khỏi trường hợp đó. Chuyển từ bản refactor sang bản upstream có thể làm mất các thay đổi cục bộ. Đọc [SECURITY.md](SECURITY.md).

## Các cải tiến refactor vẫn giữ

- Shared Desk header: [hướng dẫn tác giả](Docs/SimulationDesk.md); không thay đổi ABI `LumoraModuleV1`.
- Kiểm catalog Linux tar, Windows ZIP/bộ cài: so ID chính xác với source, báo khi thiếu, thừa, trùng, sai dòng/lớp, không chỉ đếm số lượng.
- Regression khoa học nạp DLL/SO qua ABI thật: Rơi tự do, Khí lý tưởng, Nồng độ phần trăm, Thẩm thấu, Ngày và đêm. Kiểm kết quả/đơn vị, điều khiển, reset và biên của mô hình. Chưa thẩm định khoa học đủ 189 bài.
- Vẽ polyline 2D chỉ chiếu mỗi đỉnh một lần, giữ nguyên endpoint, thứ tự, độ dày và màu; với 161 đỉnh giảm từ 320 xuống 161 phép chiếu và giữ 160 đoạn. Không phải mức tăng FPS đã đo.
- Native module vẫn chạy cùng process; chỉ nạp DLL/SO tin cậy, kể cả khi dùng `--catalog`.

## Kiểm thử

- **Linux x86-64:** GCC 14.2.0, CMake 3.31.6/Ninja, Release. Build toàn bộ host và **189/189 module**; cài vào thư mục mới, chạy chính executable `--catalog`, khớp chính xác 189 tên tệp và ID đã nạp.
- **9/9 CTest đạt:** Core (gồm lưu, sắp xếp, điều hướng và file hỏng của Bài dạy); SimulationLanguage; 5 test mô hình (FreeFall, IdealGas, Concentration, Osmosis, DayNight); SearchText (UTF-8 hợp lệ/sai, 72 byte, dấu tiếng Việt, tab/CRLF); UpdateVerification (digest, filename, trùng/thiếu, sai kích thước/hash). **8/8 unittest Python đạt**; cả hai workflow YAML đọc được.
- **Windows x64:** cross-build MinGW-w64 GCC 14 POSIX Release thành công: 378/378 bước module và 24/24 bước ứng dụng/test. Đối chiếu đúng tên 189 DLL, tất cả PE32+ x86-64, đều export `LumoraModuleV1`. Lumora.exe và sáu test executable được liên kết; host có import bcrypt.dll và các DLL hệ thống. CTest Windows nhận đúng 9 ca.
- Kiểm tra đảo: DayNight trước PR #1 thất bại ở thao tác đặt tốc độ về 0 vì tua vị trí hiển thị; DayNight sau PR #1 vượt qua cùng kiểm tra, kể cả thay tốc độ và qua nửa đêm. 189/189 bài khôi phục được byte-for-byte từ helper và suffix tương ứng (DayNight so với chính PR1); DayNight compile mẫu có section mã máy `.text` khớp PR1.
- Updater: parser C++ đọc đúng checksum từ manifest release v0.2.1 thực tế. Đối chiếu SHA-256 độc lập tệp setup 5.086.526 byte: `a0d7fd06f0e739ab122553f5b28ec46a8b16cea674c3b4c8a7d26aae879dd21a`, khớp manifest. Không chạy bộ cài kiểm tra; sự kiện HTTP thật cho thấy GitHub trả 302 HTTPS tới release-assets.githubusercontent.com rồi 200. Kiểm tra này không tuyên bố cập nhật trực tiếp từ 0.2.1 tới chính 0.2.1 (mã chỉ cho bản mới hơn).
- **Giới hạn:** chưa chạy native Windows (không có Wine), chưa thử GUI trực quan, Ctrl+V với clipboard thật, luồng cài/xuống/khởi động lại thật, MSVC, Inno Setup, GitHub Actions runner của cây đã sửa, benchmark FPS hoặc xuất video thực tế. Máy Linux không mở được Xvfb. Không coi các phần chưa chạy là PASS.
