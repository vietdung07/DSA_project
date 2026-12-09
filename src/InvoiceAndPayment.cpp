#include "function/InvoiceAndPayment.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::BookingStatus;
    using hotel::InvoiceStatus;
    using hotel::PaymentType;
    using hotel::StayStatus;
    using hotel::data::Booking;
    using hotel::data::Customer;
    using hotel::data::Invoice;
    using hotel::data::Payment;
    using hotel::data::SharedData;
    using hotel::data::Stay;

    Invoice *FindInvoice(SharedData &data, const std::string &id)
    {
        Invoice *result = nullptr;
        data.invoices.traverse([&](Invoice &invoice)
                               {
            if (invoice.ID == id)
                result = &invoice; });
        return result;
    }

    const Invoice *FindInvoice(const SharedData &data, const std::string &id)
    {
        const Invoice *result = nullptr;
        data.invoices.traverse([&](const Invoice &invoice)
                               {
            if (invoice.ID == id)
                result = &invoice; });
        return result;
    }

    Payment *FindPayment(SharedData &data, const std::string &id)
    {
        Payment *result = nullptr;
        data.payments.traverse([&](Payment &payment)
                               {
            if (payment.ID == id)
                result = &payment; });
        return result;
    }

    const Stay *FindStay(const SharedData &data, const std::string &id)
    {
        const Stay *result = nullptr;
        data.stays.traverse([&](const Stay &stay)
                            {
            if (stay.ID == id)
                result = &stay; });
        return result;
    }

    Booking *FindBooking(SharedData &data, const std::string &id)
    {
        Booking probe;
        probe.ID = id;
        return data.bookings.find(probe);
    }

    const Customer *FindCustomer(const SharedData &data, const std::string &identifier)
    {
        const Customer *result = nullptr;
        data.customers.traverse([&](const Customer &customer)
                                {
            if (customer.ID == identifier || customer.IdentityNumber == identifier)
                result = &customer; });
        return result;
    }

    std::string NewInvoiceID(const SharedData &data)
    {
        const std::string date = hotel::management::Today();
        const std::string datePart = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "INV-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            if (!FindInvoice(data, candidate.str()))
                return candidate.str();
        }
    }

    std::string NewPaymentID(const SharedData &data)
    {
        const std::string date = hotel::management::Today();
        const std::string datePart = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "PAY-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            bool exists = false;
            data.payments.traverse([&](const Payment &payment)
                                   {
                if (payment.ID == candidate.str())
                    exists = true; });
            if (!exists)
                return candidate.str();
        }
    }

    double PaidAmount(const SharedData &data, const std::string &invoiceID)
    {
        double balance = 0.0;
        data.payments.traverse([&](const Payment &payment)
                               {
            if (payment.InvoiceID == invoiceID)
                balance += payment.Type == PaymentType::Charge ? payment.Amount : -payment.Amount; });
        return balance;
    }

    double RefundAmountForPayment(const SharedData &data, const std::string &paymentID)
    {
        double refunded = 0.0;
        data.payments.traverse([&](const Payment &payment)
                               {
            if (payment.Type == PaymentType::Refund && payment.RelatedPaymentID == paymentID)
                refunded += payment.Amount; });
        return refunded;
    }

    double InvoiceBalance(const SharedData &data, const Invoice &invoice)
    {
        return invoice.TotalAmount - PaidAmount(data, invoice.ID);
    }

    InvoiceStatus CalculateStatus(const SharedData &data, const Invoice &invoice)
    {
        if (invoice.Status == InvoiceStatus::Cancelled)
            return InvoiceStatus::Cancelled;
        if (invoice.TotalAmount <= 0.005)
            return InvoiceStatus::Paid;
        const double paid = PaidAmount(data, invoice.ID);
        if (paid <= 0.005)
            return InvoiceStatus::Unpaid;
        if (InvoiceBalance(data, invoice) <= 0.005)
            return InvoiceStatus::Paid;
        return InvoiceStatus::PartiallyPaid;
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

    void RefreshInvoiceStatus(SharedData &data, Invoice &invoice)
    {
        invoice.Status = CalculateStatus(data, invoice);
    }

    void PrintInvoice(const SharedData &data, const Invoice &invoice)
    {
        std::cout << "Ma hoa don: " << invoice.ID << '\n'
                  << "Ma luu tru: " << invoice.StayID << '\n'
                  << "Khach hang: " << invoice.CustomerID << '\n'
                  << "Ngay phat hanh/den han: " << invoice.IssueDate << " / " << invoice.DueDate << '\n'
                  << "Tien phong: " << std::fixed << std::setprecision(2) << invoice.RoomCharge << '\n'
                  << "Tien dich vu: " << invoice.ServiceCharge << '\n'
                  << "Giam gia: " << invoice.Discount << '\n'
                  << "Thue/phu thu: " << invoice.Tax << '\n'
                  << "Tong cong: " << invoice.TotalAmount << '\n'
                  << "Da thanh toan (net): " << PaidAmount(data, invoice.ID) << '\n'
                  << "Con phai thu: " << InvoiceBalance(data, invoice) << '\n'
                  << "Trang thai: " << InvoiceStatusName(CalculateStatus(data, invoice)) << '\n'
                  << std::defaultfloat;
    }

    void PrintPayment(const Payment &payment)
    {
        std::cout << (payment.Type == PaymentType::Refund ? "Hoan tien " : "Thanh toan ")
                  << payment.ID << " | invoice " << payment.InvoiceID << " | "
                  << std::fixed << std::setprecision(2) << payment.Amount
                  << " | " << payment.PaymentDate << " | " << payment.PaymentMethod
                  << " | ref " << payment.TransactionReference;
        if (!payment.RelatedPaymentID.empty())
            std::cout << " | giao dich goc " << payment.RelatedPaymentID;
        if (!payment.Reason.empty())
            std::cout << " | ly do " << payment.Reason;
        std::cout << '\n'
                  << std::defaultfloat;
    }

    bool InvoiceMatches(const SharedData &data, const Invoice &invoice, const std::string &query)
    {
        std::ostringstream fields;
        fields << invoice.ID << ' ' << invoice.StayID << ' ' << invoice.CustomerID << ' '
               << invoice.IssueDate << ' ' << invoice.DueDate << ' ' << InvoiceStatusName(CalculateStatus(data, invoice));
        if (const Customer *customer = FindCustomer(data, invoice.CustomerID))
            fields << ' ' << customer->FullName << ' ' << customer->IdentityNumber;
        return hotel::management::Lowercase(fields.str()).find(hotel::management::Lowercase(query)) != std::string::npos;
    }
}

void CreateInvoice()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string stayID;
    if (!hotel::management::ReadText("Ma luu tru: ", stayID))
        return;
    const Stay *stay = FindStay(data, stayID);
    if (!stay)
    {
        std::cout << "Khong tim thay luot luu tru.\n";
        return;
    }
    if (stay->Status != StayStatus::Completed)
    {
        std::cout << "Chi tao hoa don sau khi stay da check-out.\n";
        return;
    }
    bool existing = false;
    data.invoices.traverse([&](const Invoice &invoice)
                           {
        if (invoice.StayID == stayID && invoice.Status != InvoiceStatus::Cancelled)
            existing = true; });
    if (existing)
    {
        std::cout << "Stay da co hoa don; khong tao trung lap.\n";
        return;
    }
    Booking *const booking = FindBooking(data, stay->BookingID);
    if (!booking)
    {
        std::cout << "Khong tim thay booking lien quan.\n";
        return;
    }
    long long nights = hotel::management::NightsBetween(stay->ActualCheckIn, stay->ActualCheckOut);
    if (nights < 1)
        nights = 1;
    Invoice invoice{};
    invoice.ID = NewInvoiceID(data);
    invoice.StayID = stay->ID;
    invoice.CustomerID = stay->CustomerID;
    invoice.IssueDate = hotel::management::Today();
    invoice.DueDate = invoice.IssueDate;
    invoice.RoomCharge = booking->PricePerNight * static_cast<double>(nights);
    invoice.ServiceCharge = 0.0;
    invoice.Status = InvoiceStatus::Unpaid;
    if (!hotel::management::ReadNumber("Giam gia (0 neu khong co): ", invoice.Discount) ||
        !hotel::management::ReadNumber("Thue/phu thu, so tien (0 neu khong co): ", invoice.Tax))
        return;
    if (invoice.Discount < 0.0 || invoice.Tax < 0.0 ||
        invoice.Discount > invoice.RoomCharge + invoice.ServiceCharge)
    {
        std::cout << "Giam gia/thue khong hop le.\n";
        return;
    }
    invoice.TotalAmount = invoice.RoomCharge + invoice.ServiceCharge + invoice.Tax - invoice.Discount;
    if (!std::isfinite(invoice.TotalAmount))
    {
        std::cout << "Tong hoa don vuot gioi han tinh toan.\n";
        return;
    }
    if (invoice.TotalAmount <= 0.005)
        invoice.Status = InvoiceStatus::Paid;
    PrintInvoice(data, invoice);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Tao hoa don?", confirmed) || !confirmed)
        return;
    data.invoices.pushBack(invoice);
    std::cout << "Da tao hoa don " << invoice.ID << ".\n";
}

void ViewInvoiceDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma hoa don: ", id))
        return;
    const Invoice *invoice = FindInvoice(data, id);
    if (!invoice)
    {
        std::cout << "Khong tim thay hoa don.\n";
        return;
    }
    PrintInvoice(data, *invoice);
    data.payments.traverse([&](const Payment &payment)
                           {
        if (payment.InvoiceID == id)
            PrintPayment(payment); });
}

void SearchInvoice()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Nhap ma hoa don, stay, khach hang hoac trang thai: ", query) ||
        query.empty())
        return;
    bool found = false;
    data.invoices.traverse([&](const Invoice &invoice)
                           {
        if (InvoiceMatches(data, invoice, query))
        {
            std::cout << '\n';
            PrintInvoice(data, invoice);
            found = true;
        } });
    if (!found)
        std::cout << "Khong tim thay hoa don.\n";
}

void DisplayInvoiceList()
{
    const SharedData &data = hotel::data::GetSharedData();
    int filter = 0;
    std::cout << "0. Tat ca\n1. Chua thanh toan\n2. Thanh toan mot phan\n3. Da thanh toan\n4. Da huy\n";
    if (!hotel::management::ReadInteger("Loc: ", filter) || filter < 0 || filter > 4)
    {
        std::cout << "Lua chon loc khong hop le.\n";
        return;
    }
    bool found = false;
    data.invoices.traverse([&](const Invoice &invoice)
                           {
        const InvoiceStatus status = CalculateStatus(data, invoice);
        if (filter != 0 && static_cast<int>(status) != filter - 1)
            return;
        std::cout << '\n';
        PrintInvoice(data, invoice);
        found = true; });
    if (!found)
        std::cout << "Khong co hoa don phu hop.\n";
}

void UpdateInvoice()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma hoa don: ", id))
        return;
    Invoice *invoice = FindInvoice(data, id);
    if (!invoice)
    {
        std::cout << "Khong tim thay hoa don.\n";
        return;
    }
    RefreshInvoiceStatus(data, *invoice);
    if (invoice->Status == InvoiceStatus::Cancelled || PaidAmount(data, id) > 0.005)
    {
        std::cout << "Khong the sua hoa don da huy hoac da co giao dich thanh toan.\n";
        return;
    }
    PrintInvoice(data, *invoice);
    Invoice updated = *invoice;
    if (!hotel::management::ReadNumber("Giam gia moi: ", updated.Discount) ||
        !hotel::management::ReadNumber("Thue/phu thu moi: ", updated.Tax))
        return;
    if (updated.Discount < 0 || updated.Tax < 0 ||
        updated.Discount > updated.RoomCharge + updated.ServiceCharge)
    {
        std::cout << "Giam gia/thue khong hop le.\n";
        return;
    }
    updated.TotalAmount = updated.RoomCharge + updated.ServiceCharge + updated.Tax - updated.Discount;
    if (!std::isfinite(updated.TotalAmount))
    {
        std::cout << "Tong hoa don vuot gioi han tinh toan.\n";
        return;
    }
    updated.Status = updated.TotalAmount <= 0.005 ? InvoiceStatus::Paid : InvoiceStatus::Unpaid;
    PrintInvoice(data, updated);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Luu dieu chinh?", confirmed) || !confirmed)
        return;
    *invoice = std::move(updated);
    std::cout << "Da cap nhat hoa don.\n";
}

void RecordPayment()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string invoiceID;
    if (!hotel::management::ReadText("Ma hoa don: ", invoiceID))
        return;
    Invoice *invoice = FindInvoice(data, invoiceID);
    if (!invoice || invoice->Status == InvoiceStatus::Cancelled)
    {
        std::cout << "Khong tim thay hoa don hoac hoa don da huy.\n";
        return;
    }
    const double balance = InvoiceBalance(data, *invoice);
    if (balance <= 0.005)
    {
        std::cout << "Hoa don da duoc thanh toan.\n";
        return;
    }
    std::cout << "Con phai thu: " << std::fixed << std::setprecision(2) << balance << '\n'
              << std::defaultfloat;
    Payment payment{};
    payment.ID = NewPaymentID(data);
    payment.InvoiceID = invoiceID;
    payment.PaymentDate = hotel::management::Today();
    payment.Type = PaymentType::Charge;
    if (!hotel::management::ReadNumber("So tien thanh toan: ", payment.Amount) ||
        payment.Amount <= 0.0 || payment.Amount > balance + 0.005 ||
        !hotel::management::ReadText("Phuong thuc (Tien mat/Chuyen khoan/The): ", payment.PaymentMethod) ||
        payment.PaymentMethod.empty() ||
        !hotel::management::ReadText("Ma tham chieu giao dich (de trong neu khong co): ", payment.TransactionReference))
    {
        std::cout << "Thong tin thanh toan khong hop le.\n";
        return;
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Ghi nhan thanh toan?", confirmed) || !confirmed)
        return;
    data.payments.pushBack(payment);
    RefreshInvoiceStatus(data, *invoice);
    std::cout << "Da ghi nhan " << payment.ID << ". Con no "
              << std::fixed << std::setprecision(2) << InvoiceBalance(data, *invoice)
              << " | trang thai " << InvoiceStatusName(invoice->Status) << ".\n"
              << std::defaultfloat;
}

void ViewPaymentHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Nhap ma hoa don, ma khach hoac CCCD: ", query))
        return;
    const Customer *customer = FindCustomer(data, query);
    bool found = false;
    data.payments.traverse([&](const Payment &payment)
                           {
        const Invoice *invoice = FindInvoice(data, payment.InvoiceID);
        if (payment.InvoiceID == query || (customer && invoice && invoice->CustomerID == customer->ID))
        {
            PrintPayment(payment);
            found = true;
        } });
    if (!found)
        std::cout << "Khong tim thay giao dich.\n";
}

void RefundPayment()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma giao dich thanh toan goc: ", id))
        return;
    Payment *original = FindPayment(data, id);
    if (!original || original->Type != PaymentType::Charge)
    {
        std::cout << "Khong tim thay giao dich thu tien.\n";
        return;
    }
    Invoice *invoice = FindInvoice(data, original->InvoiceID);
    if (!invoice || invoice->Status == InvoiceStatus::Cancelled)
    {
        std::cout << "Hoa don khong hop le de hoan tien.\n";
        return;
    }
    const double refundable = original->Amount - RefundAmountForPayment(data, original->ID);
    if (refundable <= 0.005)
    {
        std::cout << "Giao dich da duoc hoan het.\n";
        return;
    }
    Payment refund{};
    refund.ID = NewPaymentID(data);
    refund.InvoiceID = original->InvoiceID;
    refund.Type = PaymentType::Refund;
    refund.RelatedPaymentID = original->ID;
    refund.PaymentDate = hotel::management::Today();
    std::cout << "So tien toi da co the hoan: " << std::fixed << std::setprecision(2)
              << refundable << '\n'
              << std::defaultfloat;
    if (!hotel::management::ReadNumber("So tien hoan: ", refund.Amount) ||
        refund.Amount <= 0.0 || refund.Amount > refundable + 0.005 ||
        !hotel::management::ReadText("Phuong thuc hoan: ", refund.PaymentMethod) ||
        refund.PaymentMethod.empty() || !hotel::management::ReadText("Ly do hoan: ", refund.Reason) ||
        refund.Reason.empty() ||
        !hotel::management::ReadText("Ma tham chieu (de trong neu khong co): ", refund.TransactionReference))
    {
        std::cout << "Thong tin hoan tien khong hop le.\n";
        return;
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan hoan tien?", confirmed) || !confirmed)
        return;
    data.payments.pushBack(refund);
    RefreshInvoiceStatus(data, *invoice);
    std::cout << "Da ghi nhan giao dich hoan " << refund.ID
              << ". So du hoa don hien tai: " << std::fixed << std::setprecision(2)
              << InvoiceBalance(data, *invoice) << '\n'
              << std::defaultfloat;
}

void ViewPaymentTransactionDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma giao dich: ", id))
        return;
    const Payment *payment = nullptr;
    data.payments.traverse([&](const Payment &item)
                           {
        if (item.ID == id)
            payment = &item; });
    if (!payment)
    {
        std::cout << "Khong tim thay giao dich.\n";
        return;
    }
    PrintPayment(*payment);
    const Invoice *invoice = FindInvoice(data, payment->InvoiceID);
    if (invoice)
        std::cout << "Hoa don lien quan: " << invoice->ID << " | trang thai "
                  << InvoiceStatusName(CalculateStatus(data, *invoice)) << '\n';
    if (payment->Type == PaymentType::Charge)
        std::cout << "Da hoan: " << std::fixed << std::setprecision(2)
                  << RefundAmountForPayment(data, payment->ID) << " / " << payment->Amount << '\n'
                  << std::defaultfloat;
}
