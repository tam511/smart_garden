# Smart Garden – Hệ thống vườn thông minh

Hệ thống tưới cây tự động dùng vi điều khiển ATmega328P: đọc độ ẩm đất, phát hiện mưa, theo dõi nhiệt độ – áp suất, tự bật/tắt máy bơm và cho phép giám sát, điều khiển từ điện thoại qua Bluetooth. Dự án bài tập lớn tại Trường ĐH Khoa học Tự nhiên – ĐHQG Hà Nội.

## Ảnh sản phẩm
<img width="547" height="396" alt="image" src="https://github.com/user-attachments/assets/634f79fc-321c-4bc2-9e83-36328deca635" />


## Tính năng
- Tự động bật máy bơm khi độ ẩm đất dưới ngưỡng, tắt khi đủ ẩm
- Ngưng tưới khi cảm biến phát hiện mưa
- Đo nhiệt độ và áp suất không khí
- Đo khoảng cách bằng cảm biến siêu âm [ví dụ: mực nước trong bình chứa]
- Hiển thị thông số trên màn hình LCD, LED báo trạng thái
- Giám sát và bật/tắt bơm từ điện thoại qua Bluetooth

## Sơ đồ khối
 <img width="795" height="377" alt="image" src="https://github.com/user-attachments/assets/eebc12ee-feb3-4086-9871-8f68f3cf6088" />

## Phần cứng
### Khối	Linh kiện
- Điều khiển	ATmega328P	–	Xử lý dữ liệu, điều khiển toàn hệ thống
- Cảm biến	FC-28	ADC	Đo độ ẩm đất
- Cảm biến	ST0247	ADC / Digital	Phát hiện mưa
- Cảm biến	BMP280	I²C	Đo nhiệt độ, áp suất
- Cảm biến	HC-SR04	GPIO (Trigger/Echo)	Đo khoảng cách
- Hiển thị	LCD [16x2 I²C], LED	[I²C] / GPIO	Hiển thị thông số, báo trạng thái
- Truyền thông	HC-05	UART	Kết nối Bluetooth với điện thoại
- Chấp hành	Máy bơm mini + [relay / MOSFET]	GPIO	Tưới cây


Phần mềm
Ngôn ngữ: C/C++
Vi điều khiển: ATmega328P
Công cụ: Code Vision
Ứng dụng điện thoại:  Serial Bluetooth Terminal

