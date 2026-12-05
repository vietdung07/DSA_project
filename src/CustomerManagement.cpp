#include "function/CustomerManagement.hpp"
void AddCustomer(){
// - B1: Nhập thông tin định danh khách hàng (CCCD/hộ chiếu).
// - B2: Kiểm tra khách hàng đã tồn tại chưa.
// - B3: Nếu tồn tại, thông báo và kết thúc.
// - B4: Nếu chưa tồn tại, nhập các thông tin cá nhân và liên hệ.
// - B5: Hiển thị thông tin khách hàng vừa nhập.
// - B6: Xác nhận thêm khách hàng.
// - B7: Thông báo kết quả.
}
void UpdateCustomer(){
// - B1: Nhập định danh khách hàng.
// - B2: Tìm kiếm khách hàng.
// - B3: Nếu không tồn tại, thông báo và kết thúc.
// - B4: Hiển thị thông tin hiện tại.
// - B5: Chọn trường thông tin cần cập nhật.
// - B6: Nhập thông tin mới.
// - B7: Hiển thị thông tin sau cập nhật và yêu cầu xác nhận.
// - B8: Thông báo kết quả.
}
void DeactivateCustomer(){
// - B1: Nhập định danh khách hàng.
// - B2: Tìm kiếm khách hàng.
// - B3: Nếu không tồn tại, thông báo.
// - B4: Nếu tồn tại, kiểm tra các giao dịch và nghĩa vụ còn liên quan.
// - B5: Nếu không đủ điều kiện xóa, thông báo lý do và đề xuất ngừng hoạt động.
// - B6: Nếu đủ điều kiện, hiển thị thông tin và yêu cầu xác nhận.
// - B7: Thực hiện thao tác và thông báo kết quả.
}
void SearchCustomer(){
// - B1: Nhập tiêu chí tìm kiếm (CCCD, họ tên, số điện thoại...).
// - B2: Nhập từ khóa.
// - B3: Hiển thị danh sách khách hàng phù hợp.
// - B4: Cho phép chọn một khách hàng để xem chi tiết.
}
void DisplayCustomerList(){
// - B1: Hiển thị danh sách khách hàng.
// - B2: Cho phép lọc theo trạng thái, tên, thời gian đăng ký.
// - B3: Cho phép chuyển trang và chọn khách hàng để xem chi tiết.
}
void ViewCustomerDetails(){
// - B1: Nhập định danh hoặc chọn khách hàng.
// - B2: Hiển thị thông tin định danh, liên hệ và trạng thái.
// - B3: Cho phép chuyển sang cập nhật thông tin hoặc xem lịch sử giao dịch.
}
void ViewCustomerTransactionHistory(){
// - B1: Chọn khách hàng.
// - B3: Hiển thị danh sách giao dịch.
// - B4: Cho phép chọn một giao dịch để xem chi tiết.
}
void ViewCustomerBookingHistory(){
// - B1: Chọn khách hàng.
// - B3: Hiển thị danh sách lịch sử đặt phòng.
// - B4: Cho phép chọn một đơn đặt phòng để xem chi tiết.
}
void ViewCustomerStayHistory(){
// - B1: Chọn khách hàng.
// - B3: Hiển thị danh sách lịch sử lưu trú.
// - B4: Cho phép chọn một thời điểm lưu trú để xem chi tiết.
}