#include "function/StayManagement.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::BookingStatus;
    using hotel::InvoiceStatus;
    using hotel::RoomStatus;
    using hotel::StayStatus;
    using hotel::data::Booking;
    using hotel::data::Customer;
    using hotel::data::Invoice;
    using hotel::data::Payment;
    using hotel::data::Room;
    using hotel::data::RoomKey;
    using hotel::data::SharedData;
    using hotel::data::Stay;

    Booking *FindBooking(SharedData &data, const std::string &id)
    {
        Booking probe;
        probe.ID = id;
        return data.bookings.find(probe);
    }

    const Booking *FindBooking(const SharedData &data, const std::string &id)
    {
        Booking probe;
        probe.ID = id;
        return data.bookings.find(probe);
    }

    Stay *FindStay(SharedData &data, const std::string &id)
    {
        Stay *result = nullptr;
        data.stays.traverse([&](Stay &stay)
                            {
            if (stay.ID == id)
                result = &stay; });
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

    Customer *FindCustomer(SharedData &data, const std::string &identifier)
    {
        Customer *result = nullptr;
        data.customers.traverse([&](Customer &customer)
                                {
            if (customer.ID == identifier || customer.IdentityNumber == identifier)
                result = &customer; });
        return result;
    }

    const Customer *FindCustomer(const SharedData &data, const std::string &id)
    {
        const Customer *result = nullptr;
        data.customers.traverse([&](const Customer &customer)
                                {
            if (customer.ID == id)
                result = &customer; });
        return result;
    }

    Room *FindRoom(SharedData &data, const RoomKey &key)
    {
        Room probe;
        probe.Floor = key.Floor;
        probe.RoomNumber = key.RoomNumber;
        return data.rooms.find(probe);
    }

    double PriceForRoom(const SharedData &data, const Room &room)
    {
        if (room.PricePerNight > 0.0)
            return room.PricePerNight;
        double result = 0.0;
        data.roomTypes.traverse([&](const auto &type)
                                {
            if (type.ID == room.RoomTypeID)
                result = type.BasePrice; });
        return result;
    }

    bool BookingBlocks(BookingStatus status)
    {
        return status == BookingStatus::Pending || status == BookingStatus::Confirmed;
    }

    bool Overlap(const std::string &start, const std::string &end,
                 const std::string &otherStart, const std::string &otherEnd)
    {
        return start < otherEnd && otherStart < end;
    }

    std::string StayReservedUntil(const SharedData &data, const Stay &stay)
    {
        if (!stay.ActualCheckOut.empty())
            return stay.ActualCheckOut;
        const Booking *booking = FindBooking(data, stay.BookingID);
        std::string reservedUntil = booking ? booking->CheckOutDate : hotel::management::Today();
        const std::string today = hotel::management::Today();
        if (reservedUntil < today)
            reservedUntil = today;
        return reservedUntil;
    }

    bool HasActiveStayOnRoom(const SharedData &data, const RoomKey &room,
                             const std::string &excludedStayID = {})
    {
        bool found = false;
        data.stays.traverse([&](const Stay &stay)
        {
            if (stay.ID != excludedStayID && stay.Status == StayStatus::Active &&
                stay.Room == room && stay.ActualCheckOut.empty())
                found = true;
        });
        return found;
    }

    bool RoomAvailable(const SharedData &data, const Room &room, const std::string &start,
                       const std::string &end, const std::string &excludedBookingID,
                       std::size_t guests)
    {
        if (!room.Active || room.Capacity < static_cast<int>(guests) ||
            room.Status == RoomStatus::Cleaning || room.Status == RoomStatus::Maintenance)
            return false;
        bool conflict = false;
        data.bookings.inorder([&](const Booking &booking)
                              {
            if (booking.ID != excludedBookingID && booking.Room.Floor == room.Floor &&
                booking.Room.RoomNumber == room.RoomNumber && BookingBlocks(booking.Status) &&
                Overlap(start, end, booking.CheckInDate, booking.CheckOutDate))
                conflict = true; });
        data.stays.traverse([&](const Stay &stay)
                            {
            if (stay.Status == StayStatus::Active && stay.ID != excludedBookingID &&
                stay.Room.Floor == room.Floor && stay.Room.RoomNumber == room.RoomNumber &&
                Overlap(start, end, stay.ActualCheckIn, StayReservedUntil(data, stay)))
                conflict = true; });
        return !conflict;
    }

    std::string NewStayID(const SharedData &data)
    {
        const std::string date = hotel::management::Today();
        const std::string datePart = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "ST-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            if (!FindStay(data, candidate.str()))
                return candidate.str();
        }
    }

    std::string NewInvoiceID(const SharedData &data)
    {
        const std::string date = hotel::management::Today();
        const std::string datePart = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "INV-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            bool exists = false;
            data.invoices.traverse([&](const Invoice &invoice)
                                   {
                if (invoice.ID == candidate.str())
                    exists = true; });
            if (!exists)
                return candidate.str();
        }
    }

    std::string NewPaymentID(const SharedData &data, const std::string &excludedID = {})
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
                    exists = true;
            });
            if (!exists && candidate.str() != excludedID)
                return candidate.str();
        }
    }

    std::string NextDay(const std::string &date)
    {
        std::tm value{};
        value.tm_year = std::stoi(date.substr(0, 4)) - 1900;
        value.tm_mon = std::stoi(date.substr(5, 2)) - 1;
        value.tm_mday = std::stoi(date.substr(8, 2)) + 1;
        value.tm_hour = 12;
        std::mktime(&value);
        std::ostringstream result;
        result << std::setfill('0') << std::setw(4) << value.tm_year + 1900 << '-'
               << std::setw(2) << value.tm_mon + 1 << '-'
               << std::setw(2) << value.tm_mday;
        return result.str();
    }

    bool HasInvoiceForStay(const SharedData &data, const std::string &stayID)
    {
        bool found = false;
        data.invoices.traverse([&](const Invoice &invoice)
                               {
            if (invoice.StayID == stayID && invoice.Status != InvoiceStatus::Cancelled)
                found = true; });
        return found;
    }

    bool HasGuest(const Stay &stay, const std::string &guestID)
    {
        bool found = false;
        stay.GuestIDs.traverse([&](const std::string &id)
                               {
            if (id == guestID)
                found = true; });
        return found;
    }

    void PrintStay(const SharedData &data, const Stay &stay)
    {
        const Booking *booking = FindBooking(data, stay.BookingID);
        const Customer *customer = FindCustomer(data, stay.CustomerID);
        std::cout << "Ma luu tru: " << stay.ID << '\n'
                  << "Booking: " << stay.BookingID << '\n'
                  << "Khach dai dien: " << (customer ? customer->FullName : stay.CustomerID) << '\n'
                  << "Phong: " << stay.Room.Floor << '-' << stay.Room.RoomNumber << '\n'
                  << "Check-in thuc te: " << stay.ActualCheckIn << '\n'
                  << "Check-out thuc te: "
                  << (stay.ActualCheckOut.empty() ? "Chua check-out" : stay.ActualCheckOut) << '\n'
                  << "Trang thai: " << (stay.Status == StayStatus::Active ? "Dang luu tru" : "Da ket thuc") << '\n'
                  << "Khach trong luot o:\n";
        stay.GuestIDs.traverse([&](const std::string &guestID)
                               {
            const Customer *guest = FindCustomer(data, guestID);
            std::cout << "  " << (guest ? guest->FullName : guestID) << " [" << guestID << "]\n"; });
        if (booking)
            std::cout << "Du kien tra phong: " << booking->CheckOutDate
                      << " | Gia/dem: " << std::fixed << std::setprecision(2)
                      << booking->PricePerNight << '\n';
        std::cout << std::defaultfloat;
    }

    bool StayMatches(const SharedData &data, const Stay &stay, const std::string &query)
    {
        std::ostringstream fields;
        fields << stay.ID << ' ' << stay.BookingID << ' ' << stay.CustomerID << ' '
               << stay.Room.Floor << ' ' << stay.Room.RoomNumber << ' '
               << stay.ActualCheckIn << ' ' << stay.ActualCheckOut;
        const Customer *customer = FindCustomer(data, stay.CustomerID);
        if (customer)
            fields << ' ' << customer->FullName << ' ' << customer->IdentityNumber;
        return hotel::management::Lowercase(fields.str()).find(hotel::management::Lowercase(query)) != std::string::npos;
    }
}

void CheckIn()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string bookingID;
    if (!hotel::management::ReadText("Ma booking: ", bookingID))
        return;
    Booking *booking = FindBooking(data, bookingID);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    if (booking->Status != BookingStatus::Confirmed)
    {
        std::cout << "Chi booking da xac nhan moi duoc check-in.\n";
        return;
    }
    const std::string today = hotel::management::Today();
    if (today < booking->CheckInDate || today >= booking->CheckOutDate)
    {
        std::cout << "Chi check-in trong khoang ngay booking (check-in <= hom nay < check-out).\n";
        return;
    }
    bool existingStay = false;
    data.stays.traverse([&](const Stay &stay)
                        {
        if (stay.BookingID == bookingID && stay.Status == StayStatus::Active)
            existingStay = true; });
    Room *room = FindRoom(data, booking->Room);
    if (existingStay || !room || !room->Active || room->Status == RoomStatus::Occupied ||
        HasActiveStayOnRoom(data, booking->Room) ||
        room->Status == RoomStatus::Cleaning || room->Status == RoomStatus::Maintenance)
    {
        std::cout << "Booking da co stay dang mo hoac phong khong du dieu kien check-in.\n";
        return;
    }

    int guestCount = 0;
    if (!hotel::management::ReadInteger("So khach thuc te (1 den suc chua phong): ", guestCount) ||
        guestCount < 1 || guestCount > room->Capacity)
    {
        std::cout << "So khach vuot suc chua phong hoac khong hop le.\n";
        return;
    }

    Stay stay;
    stay.ID = NewStayID(data);
    stay.BookingID = booking->ID;
    stay.CustomerID = booking->CustomerID;
    stay.Room = booking->Room;
    stay.ActualCheckIn = today;
    stay.Status = StayStatus::Active;
    for (int index = 0; index < guestCount; ++index)
    {
        std::string identifier;
        if (index == 0)
        {
            identifier = booking->CustomerID;
        }
        else if (!hotel::management::ReadText("Ma khach/CCCD nguoi luu tru: ", identifier))
        {
            return;
        }
        Customer *guest = FindCustomer(data, identifier);
        if (!guest || !guest->Active)
        {
            std::cout << "Khach luu tru khong ton tai hoac da ngung hoat dong: " << identifier << '\n';
            return;
        }
        if (HasGuest(stay, guest->ID))
        {
            std::cout << "Khong the them mot khach hai lan trong cung luot luu tru.\n";
            return;
        }
        stay.GuestIDs.pushBack(guest->ID);
    }
    std::cout << "\nThong tin check-in:\n";
    PrintStay(data, stay);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan check-in?", confirmed) || !confirmed)
        return;

    const std::string stayID = stay.ID;
    booking->NumberOfGuests = guestCount;
    data.stays.pushBack(std::move(stay));
    room->Status = RoomStatus::Occupied;
    std::cout << "Da check-in. Ma luu tru: " << stayID << '\n';
}

void CheckOut()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma luu tru can check-out: ", id))
        return;
    Stay *stay = FindStay(data, id);
    if (!stay || stay->Status != StayStatus::Active)
    {
        std::cout << "Khong tim thay luot luu tru dang hoat dong.\n";
        return;
    }
    const std::string today = hotel::management::Today();
    if (today < stay->ActualCheckIn)
    {
        std::cout << "Khong the check-out truoc ngay check-in.\n";
        return;
    }
    Booking *booking = FindBooking(data, stay->BookingID);
    Room *room = FindRoom(data, stay->Room);
    if (!booking || !room)
    {
        std::cout << "Du lieu booking/phong lien ket voi stay khong day du.\n";
        return;
    }
    if (HasInvoiceForStay(data, stay->ID))
    {
        std::cout << "Stay da co hoa don; khong the tao hoa don checkout trung lap.\n";
        return;
    }

    long long nights = hotel::management::NightsBetween(stay->ActualCheckIn, today);
    if (nights < 1)
        nights = 1;
    Invoice invoice{};
    invoice.ID = NewInvoiceID(data);
    invoice.StayID = stay->ID;
    invoice.CustomerID = stay->CustomerID;
    invoice.IssueDate = today;
    invoice.DueDate = today;
    invoice.RoomCharge = booking->PricePerNight * static_cast<double>(nights);
    invoice.TotalAmount = invoice.RoomCharge;
    invoice.Status = invoice.TotalAmount <= 0.005 ? InvoiceStatus::Paid : InvoiceStatus::Unpaid;
    if (!std::isfinite(invoice.TotalAmount))
    {
        std::cout << "Tong tien phong vuot gioi han tinh toan.\n";
        return;
    }
    std::cout << "Hoa don checkout du kien " << invoice.ID << '\n'
              << "Dem tinh phi: " << nights << '\n'
              << "Tien phong: " << std::fixed << std::setprecision(2) << invoice.RoomCharge << '\n'
              << "Tien coc da nhan: " << booking->DepositPaid << '\n'
              << std::defaultfloat;
    Payment depositPayment{};
    Payment excessDepositRefund{};
    const bool hasDeposit = booking->DepositPaid > 0.005;
    const bool hasExcessDeposit = booking->DepositPaid > invoice.TotalAmount + 0.005;
    if (hasDeposit)
    {
        depositPayment.ID = NewPaymentID(data);
        depositPayment.InvoiceID = invoice.ID;
        depositPayment.Amount = booking->DepositPaid;
        depositPayment.PaymentDate = today;
        depositPayment.PaymentMethod = "Booking deposit";
        depositPayment.TransactionReference = booking->ID;
        depositPayment.Type = hotel::PaymentType::Charge;
        depositPayment.Reason = "Applied booking deposit";
    }
    if (hasExcessDeposit)
    {
        const double refundAmount = booking->DepositPaid - invoice.TotalAmount;
        std::cout << "Tien coc vuot hoa don: " << std::fixed << std::setprecision(2)
                  << refundAmount << '\n' << std::defaultfloat;
        bool refundConfirmed = false;
        if (!hotel::management::ReadConfirmation("Xac nhan hoan phan coc vuot?", refundConfirmed) ||
            !refundConfirmed)
            return;
        excessDepositRefund.ID = NewPaymentID(data, depositPayment.ID);
        excessDepositRefund.InvoiceID = invoice.ID;
        excessDepositRefund.Amount = refundAmount;
        excessDepositRefund.PaymentDate = today;
        excessDepositRefund.PaymentMethod = "Booking deposit refund";
        excessDepositRefund.TransactionReference = booking->ID;
        excessDepositRefund.Type = hotel::PaymentType::Refund;
        excessDepositRefund.RelatedPaymentID = depositPayment.ID;
        excessDepositRefund.Reason = "Refunded deposit amount above final invoice";
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan check-out va lap hoa don?", confirmed) || !confirmed)
        return;

    if (invoice.TotalAmount <= 0.005 || (hasDeposit &&
        booking->DepositPaid - (hasExcessDeposit ? excessDepositRefund.Amount : 0.0) >= invoice.TotalAmount - 0.005))
        invoice.Status = InvoiceStatus::Paid;
    else if (hasDeposit)
        invoice.Status = InvoiceStatus::PartiallyPaid;

    data.invoices.pushBack(invoice);
    if (hasDeposit)
        data.payments.pushBack(depositPayment);
    if (hasExcessDeposit)
        data.payments.pushBack(excessDepositRefund);
    stay->ActualCheckOut = today;
    stay->Status = StayStatus::Completed;
    booking->Status = BookingStatus::Completed;
    room->Status = HasActiveStayOnRoom(data, stay->Room, stay->ID)
                       ? RoomStatus::Occupied
                       : RoomStatus::Available;
    std::cout << "Da check-out. Hoa don " << invoice.ID << " duoc tao; hay ghi nhan thanh toan trong menu hoa don.\n";
}

void ExtendStay()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma luu tru: ", id))
        return;
    Stay *stay = FindStay(data, id);
    if (!stay || stay->Status != StayStatus::Active)
    {
        std::cout << "Khong tim thay stay dang hoat dong.\n";
        return;
    }
    Booking *booking = FindBooking(data, stay->BookingID);
    if (!booking)
    {
        std::cout << "Khong tim thay booking lien quan.\n";
        return;
    }
    std::string newCheckOut;
    if (!hotel::management::ReadDate("Ngay check-out moi", newCheckOut))
        return;
    if (newCheckOut <= booking->CheckOutDate)
    {
        std::cout << "Ngay moi phai muon hon ngay check-out hien tai.\n";
        return;
    }
    bool conflict = false;
    data.bookings.inorder([&](const Booking &other)
                          {
        if (other.ID != booking->ID && other.Room == booking->Room &&
            BookingBlocks(other.Status) &&
            Overlap(booking->CheckOutDate, newCheckOut, other.CheckInDate, other.CheckOutDate))
            conflict = true; });
    if (conflict)
    {
        std::cout << "Phong da co booking tiep theo trong khoang gia han.\n";
        return;
    }
    const double newTotal = booking->PricePerNight *
                            static_cast<double>(hotel::management::NightsBetween(booking->CheckInDate, newCheckOut));
    if (!std::isfinite(newTotal) || newTotal < booking->DepositPaid)
    {
        std::cout << "Tong tien sau gia han khong hop le hoac nho hon tien coc.\n";
        return;
    }
    std::cout << "Tong cu: " << booking->TotalPrice << " | tong moi: "
              << std::fixed << std::setprecision(2) << newTotal << '\n'
              << std::defaultfloat;
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan gia han?", confirmed) || !confirmed)
        return;
    booking->CheckOutDate = newCheckOut;
    booking->TotalPrice = newTotal;
    std::cout << "Da gia han den " << newCheckOut << ".\n";
}

void TransferRoom()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma luu tru: ", id))
        return;
    Stay *stay = FindStay(data, id);
    if (!stay || stay->Status != StayStatus::Active)
    {
        std::cout << "Khong tim thay stay dang hoat dong.\n";
        return;
    }
    Booking *booking = FindBooking(data, stay->BookingID);
    Room *oldRoom = FindRoom(data, stay->Room);
    if (!booking || !oldRoom)
    {
        std::cout << "Du lieu booking/phong khong day du.\n";
        return;
    }
    RoomKey nextKey;
    if (!hotel::management::ReadInteger("Tang phong moi: ", nextKey.Floor) ||
        !hotel::management::ReadInteger("So phong moi: ", nextKey.RoomNumber))
        return;
    if (nextKey == stay->Room)
    {
        std::cout << "Phong moi trung voi phong hien tai.\n";
        return;
    }
    const std::string today = hotel::management::Today();
    const std::string tomorrow = NextDay(today);
    const std::string transferEnd = booking->CheckOutDate < tomorrow ? tomorrow : booking->CheckOutDate;
    Room *newRoom = FindRoom(data, nextKey);
    if (!newRoom || newRoom->Status == RoomStatus::Occupied ||
        !RoomAvailable(data, *newRoom, today, transferEnd, booking->ID, stay->GuestIDs.size()))
    {
        std::cout << "Phong moi khong ton tai, khong du suc chua hoac khong kha dung.\n";
        return;
    }
    const double newRate = PriceForRoom(data, *newRoom);
    const double newTotal = newRate *
                            static_cast<double>(hotel::management::NightsBetween(
                                booking->CheckInDate, transferEnd));
    if (!std::isfinite(newTotal) || newTotal < booking->DepositPaid)
    {
        std::cout << "Gia phong moi khong hop le hoac tong tien thap hon tien coc.\n";
        return;
    }
    std::cout << "Phong cu: " << stay->Room.Floor << '-' << stay->Room.RoomNumber
              << " | phong moi: " << nextKey.Floor << '-' << nextKey.RoomNumber << '\n'
              << "Tong tien moi: " << std::fixed << std::setprecision(2) << newTotal << '\n'
              << std::defaultfloat;
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan chuyen phong?", confirmed) || !confirmed)
        return;
    oldRoom->Status = HasActiveStayOnRoom(data, stay->Room, stay->ID)
                          ? RoomStatus::Occupied
                          : RoomStatus::Available;
    newRoom->Status = RoomStatus::Occupied;
    stay->Room = nextKey;
    booking->Room = nextKey;
    booking->CheckOutDate = transferEnd;
    booking->PricePerNight = newRate;
    booking->TotalPrice = newTotal;
    std::cout << "Da chuyen phong.\n";
}

void AddGuestToStay()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma luu tru: ", id))
        return;
    Stay *stay = FindStay(data, id);
    if (!stay || stay->Status != StayStatus::Active)
    {
        std::cout << "Khong tim thay stay dang hoat dong.\n";
        return;
    }
    Room *room = FindRoom(data, stay->Room);
    if (!room || stay->GuestIDs.size() >= static_cast<std::size_t>(room->Capacity))
    {
        std::cout << "Da dat suc chua phong hoac khong tim thay phong.\n";
        return;
    }
    std::string identifier;
    if (!hotel::management::ReadText("Ma khach/CCCD nguoi can them: ", identifier))
        return;
    Customer *customer = FindCustomer(data, identifier);
    if (!customer || !customer->Active)
    {
        std::cout << "Khach khong ton tai hoac da ngung hoat dong.\n";
        return;
    }
    if (HasGuest(*stay, customer->ID))
    {
        std::cout << "Khach da co trong stay.\n";
        return;
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Them khach vao luot luu tru?", confirmed) || !confirmed)
        return;
    stay->GuestIDs.pushBack(customer->ID);
    std::cout << "Da them " << customer->FullName << " vao luot luu tru.\n";
}

void UpdateStayGuest()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    std::string oldIdentifier;
    std::string newIdentifier;
    if (!hotel::management::ReadText("Ma luu tru: ", id))
        return;
    Stay *stay = FindStay(data, id);
    if (!stay || stay->Status != StayStatus::Active)
    {
        std::cout << "Khong tim thay stay dang hoat dong.\n";
        return;
    }
    if (!hotel::management::ReadText("Ma khach hien tai trong stay: ", oldIdentifier) ||
        !hotel::management::ReadText("Ma/CCCD khach thay the: ", newIdentifier))
        return;
    Customer *replacement = FindCustomer(data, newIdentifier);
    if (!replacement || !replacement->Active)
    {
        std::cout << "Khach thay the khong ton tai hoac da ngung hoat dong.\n";
        return;
    }
    Customer *oldGuest = FindCustomer(data, oldIdentifier);
    if (!oldGuest || !HasGuest(*stay, oldGuest->ID) || HasGuest(*stay, replacement->ID))
    {
        std::cout << "Khach cu khong thuoc stay hoac khach moi da co trong stay.\n";
        return;
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Thay khach luu tru?", confirmed) || !confirmed)
        return;
    hotel::data::IDList updatedGuests;
    stay->GuestIDs.traverse([&](const std::string &guestID)
                            { updatedGuests.pushBack(guestID == oldGuest->ID ? replacement->ID : guestID); });
    stay->GuestIDs = std::move(updatedGuests);
    std::cout << "Da cap nhat khach trong stay.\n";
}

void ViewStayDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma luu tru: ", id))
        return;
    const Stay *stay = FindStay(data, id);
    if (!stay)
    {
        std::cout << "Khong tim thay luot luu tru.\n";
        return;
    }
    PrintStay(data, *stay);
}

void SearchStay()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Tim theo ma stay, booking, phong, khach hoac ngay: ", query) ||
        query.empty())
        return;
    bool found = false;
    data.stays.traverse([&](const Stay &stay)
                        {
        if (StayMatches(data, stay, query))
        {
            std::cout << '\n';
            PrintStay(data, stay);
            found = true;
        } });
    if (!found)
        std::cout << "Khong tim thay stay.\n";
}

void DisplayCurrentStayList()
{
    const SharedData &data = hotel::data::GetSharedData();
    bool found = false;
    data.stays.traverse([&](const Stay &stay)
                        {
        if (stay.Status == StayStatus::Active)
        {
            std::cout << '\n';
            PrintStay(data, stay);
            found = true;
        } });
    if (!found)
        std::cout << "Hien khong co khach dang luu tru.\n";
}

void ViewStayHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string identifier;
    if (!hotel::management::ReadText("Ma khach/CCCD (de trong de xem tat ca): ", identifier))
        return;
    const Customer *customer = identifier.empty() ? nullptr : FindCustomer(data, identifier);
    if (!identifier.empty() && !customer)
    {
        std::cout << "Khong tim thay khach hang.\n";
        return;
    }
    bool found = false;
    data.stays.traverse([&](const Stay &stay)
                        {
        bool belongs = customer == nullptr || stay.CustomerID == customer->ID;
        if (customer)
            stay.GuestIDs.traverse([&](const std::string &guestID)
            {
                if (guestID == customer->ID)
                    belongs = true;
            });
        if (belongs)
        {
            std::cout << '\n';
            PrintStay(data, stay);
            found = true;
        } });
    if (!found)
        std::cout << "Khong co lich su luu tru phu hop.\n";
}
