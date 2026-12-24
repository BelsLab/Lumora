# Benchmark phép chiếu của Lumora

Từ thư mục gốc, build và chạy với cùng toolchain C++20 và SDK raylib mà ứng dụng sử dụng.

```sh
cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --config Release --target benchmark-projection --parallel
```

Target tự build các module và chạy `ProjectionBenchmark`. Kết quả từng mẫu nằm trong `Build/projection-benchmark-Release.csv`. Công cụ đối chiếu toàn bộ ID đã nạp với tên tệp trong `Simulations/` và báo lỗi nếu thiếu bài, thừa bài hoặc nạp module thất bại. Với bộ 189 bài hiện tại, CSV có 756 dòng kết quả.

Mỗi bài được nạp qua ABI của Lumora và lấy mẫu ở Flat và Orbit, khi mới mở và sau 60 bước cố định cho bài có chuyển động. Benchmark chạy lại các tọa độ thu được từ callback của bài. Mỗi mẫu có một lượt khởi động và chín cặp đo xen kẽ. Số đo cache bao gồm chi phí chuẩn bị camera mỗi khung. CSV lưu số điểm, sai số so với raylib, thời gian mỗi khung và hệ số tăng tốc. Mẫu không có điểm chiếu ghi `N/A`. Kết quả đo chi phí phép chiếu CPU, còn FPS toàn ứng dụng cần phép đo riêng.

`ProjectionDragTests` chạy `Player::frame()` với thông số cửa sổ mô phỏng và các hàm chiếu, bắt điểm và dựng tia thật của raylib. Chế độ mặc định chạy được trên CI không có driver OpenGL. Test giữ điểm đang kéo khi đổi camera, zoom hoặc viewport, rồi kiểm tra chọn lại điểm, thả chuột và giới hạn tọa độ.

```sh
cmake --build Build --config Release --target ProjectionDragTests
ctest --test-dir Build -C Release -R ProjectionDragTests --output-on-failure
```

Để chạy cùng ca kiểm thử với cửa sổ và framebuffer thật, bật `LUMORA_TEST_DESKTOP_DRAG` trên máy có OpenGL tương thích.

```sh
cmake -S . -B Build-Desktop -DCMAKE_BUILD_TYPE=Release -DLUMORA_TEST_DESKTOP_DRAG=ON
cmake --build Build-Desktop --config Release --target ProjectionDragTests
ctest --test-dir Build-Desktop -C Release -R ProjectionDragTests --output-on-failure
```
