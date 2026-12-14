#include "function/CustomerManagement.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::BookingStatus;
    using hotel::InvoiceStatus;
    using hotel::StayStatus;
    using hotel::data::Booking;
    using hotel::data::Customer;
    using hotel::data::Invoice;
    using hotel::data::Payment;
    using hotel::data::SharedData;
    using hotel::data::Stay;

    Customer *FindCustomer(SharedData &data, const std::string &identifier)
    {
        Customer *result = nullptr;
        data.customers.traverse([&](Customer &customer)
        {
            if (customer.ID == identifier || customer.IdentityNumber == identifier)
                result = &customer;
        });
        return result;
    }

    const Customer *FindCustomer(const SharedData &data, const std::string &identifier)
    {
        const Customer *result = nullptr;
        data.customers.traverse([&](const Customer &customer)
        {
            if (customer.ID == identifier || customer.IdentityNumber == identifier)
                result = &customer;
        });
        return result;
    }

    std::string NewCustomerID(const SharedData &data)
    {
        const std::string today = hotel::management::Today();
        const std::string datePart = today.substr(0, 4) + today.substr(5, 2) + today.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "C-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            if (!FindCustomer(data, candidate.str()))
                return candidate.str();
        }
    }

    const char *InvoiceStatusName(InvoiceStatus status)
    {
        switch (status)
        {
        case InvoiceStatus::Unpaid:
            return "Chua thanh toan";
        case InvoiceStatus::PartiallyPaid:
            return "Thanh toan mot phan";
        case InvoiceStatus::Paid:
            return "Da thanh toan";
        case InvoiceStatus::Cancelled:
            return "Da huy";
        }
        return "Khong ro";
    }

    double InvoiceBalance(const SharedData &data, const Invoice &invoice)
    {
        double balance = invoice.TotalAmount;
        data.payments.traverse([&](const Payment &payment)
        {
            if (payment.InvoiceID == invoice.ID)
                balance += payment.Type == hotel::PaymentType::Refund ? payment.Amount : -payment.Amount;
        });
        return balance;
    }

    bool HasOutstandingInvoice(const SharedData &data, const std::string &customerID)
    {
        bool outstanding = false;
        data.invoices.traverse([&](const Invoice &invoice)
        {
            if (invoice.CustomerID == customerID && invoice.Status != InvoiceStatus::Cancelled &&
                InvoiceBalance(data, invoice) > 0.005)
                outstanding = true;
        });
        return outstanding;
    }

    bool HasActiveStay(const SharedData &data, const std::string &customerID)
    {
        bool active = false;
        data.stays.traverse([&](const Stay &stay)
        {
            if (stay.Status == StayStatus::Active)
            {
                stay.GuestIDs.traverse([&](const std::string &guestID)
                {
                    if (guestID == customerID)
                        active = true;
                });
            }
        });
        return active;
    }

    void PrintCustomer(const Customer &customer)
    {
        std::cout << "Ma khach: " << customer.ID << '\n'
                  << "Ho ten: " << customer.FullName << '\n'
                  << "CCCD/Ho chieu: " << customer.IdentityNumber << '\n'
                  << "Dien thoai: " << customer.PhoneNumber << '\n'
                  << "Email: " << customer.Email << '\n'
                  << "Dia chi: " << customer.Address << '\n'
                  << "Trang thai: " << (customer.Active ? "Dang hoat dong" : "Da ngung hoat dong") << '\n';
    }

    bool CustomerMatches(const Customer &customer, const std::string &query)
    {
        std::ostringstream fields;
        fields << customer.ID << ' ' << customer.FullName << ' ' << customer.IdentityNumber << ' '
               << customer.PhoneNumber << ' ' << customer.Email << ' ' << customer.Address;
        return hotel::management::Lowercase(fields.str()).find(
                   hotel::management::Lowercase(query)) != std::string::npos;
    }

    std::string BookingStatusText(BookingStatus status)
    {
        switch (status)
        {
        case BookingStatus::Pending:
            return "Cho xac nhan";
        case BookingStatus::Confirmed:
            return "Da xac nhan";
        case BookingStatus::Cancelled:
            return "Da huy";
        case BookingStatus::NoShow:
            return "Khong den";
        case BookingStatus::Completed:
            return "Hoan tat";
        }
        return "Khong ro";
    }
}

void AddCustomer()
{
    SharedData &data = hotel::data::GetSharedData();
    Customer customer;
    if (!hotel::management::ReadText("CCCD/Ho chieu: ", customer.IdentityNumber) ||
        customer.IdentityNumber.empty())
    {
        std::cout << "Thong tin dinh danh khong hop le.\n";
        return;
    }
    if (FindCustomer(data, customer.IdentityNumber))
    {
        std::cout << "Khach hang voi dinh danh nay da ton tai.\n";
        return;
    }
    if (!hotel::management::ReadText("Ho va ten: ", customer.FullName) || customer.FullName.empty() ||
        !hotel::management::ReadText("So dien thoai: ", customer.PhoneNumber) ||
        !hotel::management::ReadText("Email: ", customer.Email) ||
        !hotel::management::ReadText("Dia chi: ", customer.Address))
        return;

    customer.ID = NewCustomerID(data);
    customer.Active = true;
    std::cout << "\nThong tin khach hang:\n";
    PrintCustomer(customer);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan them khach hang?", confirmed) || !confirmed)
    {
        std::cout << "Da huy thao tac.\n";
        return;
    }
    data.customers.pushBack(customer);
    std::cout << "Da them khach hang " << customer.ID << ".\n";
}

void UpdateCustomer()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    if (!customer->Active)
    {
        std::cout << "Khach hang da ngung hoat dong; khong the cap nhat.\n";
        return;
    }
    PrintCustomer(*customer);
    std::cout << "1. Ho ten\n2. CCCD/Ho chieu\n3. Dien thoai\n4. Email\n5. Dia chi\n";
    int choice = 0;
    if (!hotel::management::ReadInteger("Chon truong can cap nhat: ", choice))
        return;
    std::string value;
    if (!hotel::management::ReadText("Gia tri moi: ", value) || value.empty())
    {
        std::cout << "Gia tri khong duoc de trong.\n";
        return;
    }
    if (choice == 2)
    {
        const Customer *duplicate = FindCustomer(data, value);
        if (duplicate && duplicate != customer)
        {
            std::cout << "Dinh danh nay da duoc su dung.\n";
            return;
        }
    }
    Customer updated = *customer;
    switch (choice)
    {
    case 1:
        updated.FullName = value;
        break;
    case 2:
        updated.IdentityNumber = value;
        break;
    case 3:
        updated.PhoneNumber = value;
        break;
    case 4:
        updated.Email = value;
        break;
    case 5:
        updated.Address = value;
        break;
    default:
        std::cout << "Lua chon khong hop le.\n";
        return;
    }
    PrintCustomer(updated);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Luu thay doi?", confirmed) || !confirmed)
        return;
    *customer = std::move(updated);
    std::cout << "Da cap nhat khach hang.\n";
}

void DeactivateCustomer()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    if (!customer->Active)
    {
        std::cout << "Khach hang da ngung hoat dong.\n";
        return;
    }

    bool futureBooking = false;
    data.bookings.inorder([&](const Booking &booking)
    {
        if (booking.CustomerID == customer->ID &&
            (booking.Status == BookingStatus::Pending || booking.Status == BookingStatus::Confirmed) &&
            booking.CheckOutDate >= hotel::management::Today())
            futureBooking = true;
    });
    if (HasActiveStay(data, customer->ID) || futureBooking || HasOutstandingInvoice(data, customer->ID))
    {
        std::cout << "Khong the ngung hoat dong: khach con luu tru, booking hieu luc hoac hoa don no.\n";
        return;
    }
    PrintCustomer(*customer);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Ngung hoat dong khach hang?", confirmed) || !confirmed)
        return;
    customer->Active = false;
    std::cout << "Da ngung hoat dong khach hang; lich su duoc giu lai.\n";
}

void ReactivateCustomer()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    if (customer->Active)
    {
        std::cout << "Khach hang dang hoat dong.\n";
        return;
    }

    PrintCustomer(*customer);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Kich hoat lai khach hang?", confirmed) || !confirmed)
        return;
    customer->Active = true;
    std::cout << "Da kich hoat lai khach hang.\n";
}

void SearchCustomer()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Nhap ma, ten, CCCD, dien thoai hoac email: ", query) || query.empty())
        return;
    bool found = false;
    data.customers.traverse([&](const Customer &customer)
    {
        if (CustomerMatches(customer, query))
        {
            std::cout << '\n';
            PrintCustomer(customer);
            found = true;
        }
    });
    if (!found)
        std::cout << "Khong tim thay khach hang.\n";
}

void DisplayCustomerList()
{
    const SharedData &data = hotel::data::GetSharedData();
    int filter = 0;
    std::cout << "1. Khach dang hoat dong\n2. Khach da ngung hoat dong\n0. Tat ca\n";
    if (!hotel::management::ReadInteger("Loc: ", filter) || filter < 0 || filter > 2)
    {
        std::cout << "Lua chon loc khong hop le.\n";
        return;
    }
    bool found = false;
    data.customers.traverse([&](const Customer &customer)
    {
        if (filter == 1 && !customer.Active)
            return;
        if (filter == 2 && customer.Active)
            return;
        std::cout << '\n';
        PrintCustomer(customer);
        found = true;
    });
    if (!found)
        std::cout << "Danh sach khach hang trong.\n";
}

void ViewCustomerDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    const Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    PrintCustomer(*customer);
    int choice = 0;
    std::cout << "0. Xong\n1. Cap nhat\n2. Booking\n3. Luu tru\n4. Giao dich\n";
    if (!hotel::management::ReadInteger("Chon thao tac: ", choice))
        return;
    switch (choice)
    {
    case 1:
        UpdateCustomer();
        break;
    case 2:
        ViewCustomerBookingHistory();
        break;
    case 3:
        ViewCustomerStayHistory();
        break;
    case 4:
        ViewCustomerTransactionHistory();
        break;
    default:
        break;
    }
}

void ViewCustomerTransactionHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    const Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    bool found = false;
    data.invoices.traverse([&](const Invoice &invoice)
    {
        if (invoice.CustomerID != customer->ID)
            return;
        std::cout << "\nHoa don " << invoice.ID << " | " << invoice.IssueDate
                  << " | Tong " << std::fixed << std::setprecision(2) << invoice.TotalAmount
                  << " | Con no " << InvoiceBalance(data, invoice)
                  << " | " << InvoiceStatusName(invoice.Status) << '\n';
        data.payments.traverse([&](const Payment &payment)
        {
            if (payment.InvoiceID == invoice.ID)
            {
                std::cout << "  " << (payment.Type == hotel::PaymentType::Refund ? "Hoan tien " : "Thanh toan ")
                          << payment.ID << " | " << payment.PaymentDate << " | "
                          << payment.Amount << " | " << payment.PaymentMethod << " | "
                          << payment.Reason << '\n';
            }
        });
        found = true;
    });
    std::cout << std::defaultfloat;
    if (!found)
        std::cout << "Khach hang chua co giao dich hoa don.\n";
}

void ViewCustomerBookingHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    const Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    bool found = false;
    data.bookings.inorder([&](const Booking &booking)
    {
        if (booking.CustomerID == customer->ID)
        {
            std::cout << booking.ID << " | phong " << booking.Room.Floor << '-'
                      << booking.Room.RoomNumber << " | " << booking.CheckInDate << " -> "
                      << booking.CheckOutDate << " | " << BookingStatusText(booking.Status) << '\n';
            found = true;
        }
    });
    if (!found)
        std::cout << "Khach hang chua co booking.\n";
}

void ViewCustomerStayHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Nhap ma khach hoac CCCD/ho chieu: ", identifier))
        return;
    const Customer *customer = FindCustomer(data, identifier);
    if (!customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    bool found = false;
    data.stays.traverse([&](const Stay &stay)
    {
        bool belongs = stay.CustomerID == customer->ID;
        stay.GuestIDs.traverse([&](const std::string &guestID)
        {
            if (guestID == customer->ID)
                belongs = true;
        });
        if (belongs)
        {
            std::cout << stay.ID << " | booking " << stay.BookingID << " | phong "
                      << stay.Room.Floor << '-' << stay.Room.RoomNumber << " | "
                      << stay.ActualCheckIn << " -> "
                      << (stay.ActualCheckOut.empty() ? "Dang luu tru" : stay.ActualCheckOut)
                      << " | " << (stay.Status == StayStatus::Active ? "Dang o" : "Da ket thuc") << '\n';
            found = true;
        }
    });
    if (!found)
        std::cout << "Khach hang chua co luot luu tru.\n";
}
