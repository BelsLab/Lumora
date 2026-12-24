# Bản dịch giao diện và thư viện bài học

Bản tiếng Anh `Resources/Languages/en.ini` hiện có:

- Tên hiển thị được dịch từ tên tiếng Việt của **189/189** bài tích hợp (các ID không đổi).
- **87** nhãn ổn định dùng chung cho điều khiển hiển thị, mô hình, đối chiếu, xem lại, dụng cụ đo và nút câu hỏi.
- **3.289** mục dịch riêng cho bài, ngoài tên và cờ sử dụng nhãn chung. Bao gồm nhóm điều khiển/đại lượng/đơn vị của 80 bài đồ thị, điều hướng của 55 bài ghép mô tả, và phần câu hỏi, đáp án, nhãn tĩnh của hai bài mẫu FreeFall (Rơi tự do) và IdealGas (Phương trình khí lý tưởng).

## Tra khóa

`[General]` vẫn dành cho giao diện ứng dụng. `[<ID-Bài>]` giữ tên tiếng Anh ở khóa `Name` và có thể định nghĩa nhãn tĩnh của chính bài. Khóa `@Common=1` cho phép dùng thêm các nhãn từ `[Simulation.Common]`, chỉ cho các tiền tố `Desk.`, `Display.`, `Task.`, `Tool.`, `Replay.`, `Book.`. Bản dịch riêng không rỗng luôn ưu tiên; nếu không có bản dịch phù hợp, chữ nhúng trong module vẫn được dùng. Hai tên `@Common` và `Simulation.Common` dành riêng cho cơ chế dịch này.

Ví dụ:

```ini
[Simulation.Common]
Desk.Live=Model

[FreeFall]
Name=Free fall
@Common=1
Input=Time (s)
Task.Prompt=When does the ball with twice the mass reach the ground?
```

Chỉ đặt vào phần chung những khóa có ý nghĩa giống nhau giữa các bài. Giữ các khóa nội dung như `Task.Scene`, `Task.Prompt`, `Task.First`, `Task.Second`, `Task.Third`, `Task.Why` trong section của riêng bài. Các module ngoài không có `@Common=1` tiếp tục dùng bản dịch riêng (nếu có) và fallback gốc, không tự nhận bản dịch chung.

## Phạm vi còn thiếu

Đây **chưa phải bản Anh hóa toàn bộ nội dung khoa học**. Một số nhãn riêng, câu hỏi, lời giải và caption được tạo từ chuỗi động (chẳng hạn nhãn ghép giá trị đo với văn bản tiếng Việt) vẫn dùng tiếng Việt. Không ép dịch cả chuỗi động hoặc các ký hiệu/số; khi bổ sung nội dung, định nghĩa khóa ổn định và tách giá trị đo khỏi nhãn. Cần rà soát văn phong chuyên ngành và bố cục thực tế ở từng bài, nhất là khi chiều dài bản dịch khác bản gốc.

Kiểm tra bằng:

```sh
python Tools/test_english_catalog.py
ctest --test-dir Build -C Release -R SimulationLanguageTests --output-on-failure
```

Kiểm tra Python đối chiếu ID và tên bài với các file nguồn, khóa chung ổn định, điều khiển đồ thị và câu hỏi mẫu. Kiểm thử C++ sử dụng đúng hàm tra nhãn của player để kiểm tra thứ tự ưu tiên, opt-in, fallback, và hai gói ngôn ngữ thật. Không thay thế việc duyệt ngôn ngữ và giao diện bằng mắt. Giới hạn gói ngôn ngữ do `Lumora::MaxLanguagePack` quy định (1 MiB).
