# Benchmark phép chiếu của Lumora

Từ thư mục gốc, build và chạy với cùng toolchain C++20 và SDK raylib mà ứng dụng sử dụng.

```sh
cmake -S . -B Build -DCMAKE_BUILD_TYPE=Release
cmake --build Build --config Release --target benchmark-projection --parallel
```

Target tự build các module và chạy `ProjectionBenchmark`. Kết quả từng mẫu nằm trong `Build/projection-benchmark-Release.csv`. Công cụ đối chiếu toàn bộ ID đã nạp với tên tệp trong `Simulations/` và báo lỗi nếu thiếu bài, thừa bài hoặc nạp module thất bại. Với bộ 189 bài hiện tại, CSV có 756 dòng kết quả.

Mỗi bài được nạp qua ABI của Lumora và lấy mẫu ở Flat và Orbit, khi mới mở và sau 60 bước cố định cho bài có chuyển động. Benchmark chạy lại các tọa độ thu được từ callback của bài. Mỗi mẫu có một lượt khởi động và chín cặp đo xen kẽ. Số đo cache bao gồm chi phí chuẩn bị camera mỗi khung. CSV lưu số điểm, sai số so với raylib, thời gian mỗi khung và hệ số tăng tốc. Mẫu không có điểm chiếu ghi `N/A`. Kết quả đo chi phí phép chiếu CPU, còn FPS toàn ứng dụng cần phép đo riêng.

Kiểm tra kéo thả dùng `Player::frame()` với ngữ cảnh OpenGL. Test giữ điểm đang kéo khi đổi camera, zoom hoặc viewport, rồi kiểm tra chọn lại điểm, thả chuột và giới hạn tọa độ.

```sh
cmake --build Build --config Release --target ProjectionDragTests
ctest --test-dir Build -C Release -R ProjectionDragTests --output-on-failure
```

Trên Linux không có phiên đồ họa, chạy CTest qua `xvfb-run -a` để cung cấp màn hình ảo cho test.
