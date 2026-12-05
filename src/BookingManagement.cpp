#include "function/BookingManagement.hpp"
void CreateBooking(){
// - B1: Nhập thông tin khách hàng đại diện (CCCD).
// - B2: Kiểm tra khách hàng tồn tại.
// - B3: Nếu chưa tồn tại, hỏi có muốn tạo khách hàng mới không.
// - B4: Nhập thời gian check-in dự kiến và check-out dự kiến.
// - B5: Kiểm tra thời gian hợp lệ (check-out phải sau check-in).
// - B6: Chọn loại phòng hoặc các tiêu chí phòng mong muốn.
// - B7: Nhập số lượng phòng cần đặt.
// - B8: Nhập số lượng khách dự kiến cho từng phòng.
// - B9: Kiểm tra khả năng đáp ứng của khách sạn.
// - B10: Hiển thị danh sách phòng khả dụng.
// - B11: Chọn phòng cụ thể cho từng yêu cầu.
// - B12: Hiển thị chi tiết đặt phòng, thời gian, giá và tổng tiền dự kiến.
// - B13: Xác nhận tạo đặt phòng.
// - B14: Thông báo mã đặt phòng và trạng thái hiện tại.
}
void UpdateBooking(){
// - B1: Nhập mã đặt phòng.
// - B2: Kiểm tra tồn tại.
// - B3: Kiểm tra trạng thái đặt phòng có cho phép cập nhật không.
// - B4: Hiển thị thông tin đặt phòng hiện tại.
// - B5: Chọn thông tin cần thay đổi (thời gian, số lượng khách, phòng...).
// - B6: Nhập thông tin mới.
// - B7: Kiểm tra khả năng đáp ứng của khách sạn.
// - B8: Hiển thị thông tin và giá mới.
// - B9: Xác nhận cập nhật.
// - B10: Thông báo kết quả.
}
void ConfirmBooking(){
// - B1: Nhập mã đặt phòng.
// - B2: Hiển thị thông tin đặt phòng.
// - B3: Kiểm tra trạng thái hiện tại.
// - B4: Kiểm tra khả năng cung cấp phòng.
// - B5: Hiển thị số tiền đặt cọc yêu cầu nếu có.
// - B6: Xác nhận đặt phòng.
// - B7: Cập nhật trạng thái và thông báo kết quả.
}
void CancelBooking(){
// - B1: Nhập mã đặt phòng.
// - B2: Kiểm tra tồn tại và trạng thái.
// - B3: Hiển thị thông tin đặt phòng.
// - B4: Hiển thị thông tin tiền đặt cọc và điều kiện hoàn tiền nếu có.
// - B5: Nhập lý do hủy.
// - B6: Yêu cầu xác nhận hủy.
// - B7: Thông báo kết quả và thông tin hoàn tiền nếu phát sinh.
}
void SearchBooking(){
// - B1: Nhập tiêu chí tìm kiếm (mã đặt phòng, CCCD, tên khách...).
// - B2: Nhập từ khóa.
// - B3: Hiển thị kết quả.
// - B4: Cho phép xem chi tiết.
}
void DisplayBookingList(){
// - B1: Hiển thị danh sách.
// - B2: Cho phép lọc theo trạng thái, thời gian, khách hàng.
// - B3: Cho phép sắp xếp và chuyển trang.
}
void ViewBookingDetails(){
// - B1: Chọn đặt phòng.
// - B2: Hiển thị khách hàng đại diện.
// - B3: Hiển thị danh sách phòng được đặt.
// - B4: Hiển thị thời gian, giá, số lượng khách.
// - B5: Hiển thị trạng thái và lịch sử thay đổi.
// - B6: Hiển thị thông tin đặt cọc và thanh toán liên quan.
}
void CheckRoomAvailability(){
// - B1: Nhập khoảng thời gian.
// - B2: Nhập tiêu chí tìm kiếm.
// - B3: Hiển thị các phòng khả dụng.
// - B4: Cho phép lựa chọn phòng để chuyển sang quy trình tạo đặt phòng.
}
void RecordDeposit(){
// - B1: Nhập mã đặt phòng.
// - B2: Hiển thị thông tin đặt phòng và số tiền cần đặt cọc.
// - B3: Nhập số tiền thực nhận và phương thức thanh toán.
// - B4: Xác nhận ghi nhận.
// - B5: Hiển thị kết quả.
}
void RecordNoShow(){
// - B1: Chọn đặt phòng.
// - B2: Kiểm tra thời gian và trạng thái đặt phòng.
// - B3: Hiển thị thông tin đặt phòng.
// - B4: Xác nhận khách không đến.
// - B5: Cập nhật trạng thái No-show.
// - B6: Xử lý tiền đặt cọc nếu có theo chính sách.
// - B7: Thông báo kết quả.
}