#include "function/BookingManagement.hpp"

#include "data/SharedData.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>


namespace
{
    using hotel::BookingStatus;
    using hotel::RoomStatus;
    using hotel::StayStatus;
    using hotel::data::Booking;
    using hotel::data::BookingList;
    using hotel::data::Customer;
    using hotel::data::Room;
    using hotel::data::RoomKey;
    using hotel::data::SharedData;

    bool ReadLine(const std::string &prompt, std::string &value)
    {
        std::cout << prompt;
        if (!std::getline(std::cin, value))
            return false;
        return true;
    }

    bool ReadInteger(const std::string &prompt, int &value)
    {
        for (;;)
        {
            std::string line;
            if (!ReadLine(prompt, line))
                return false;

            std::istringstream input(line);
            char extra = '\0';
            if ((input >> value) && !(input >> extra))
                return true;
            std::cout << "Gia tri phai la so nguyen hop le.\n";
        }
    }

    bool ReadAmount(const std::string &prompt, double &value)
    {
        for (;;)
        {
            std::string line;
            if (!ReadLine(prompt, line))
                return false;

            std::istringstream input(line);
            char extra = '\0';
            if ((input >> value) && !(input >> extra) && std::isfinite(value))
                return true;
            std::cout << "Gia tri tien khong hop le.\n";
        }
    }

    bool ReadYesNo(const std::string &prompt, bool &answer)
    {
        for (;;)
        {
            std::string line;
            if (!ReadLine(prompt + " (y/n): ", line))
                return false;
            if (line == "y" || line == "Y")
            {
                answer = true;
                return true;
            }
            if (line == "n" || line == "N")
            {
                answer = false;
                return true;
            }
            std::cout << "Vui long nhap y hoac n.\n";
        }
    }

    bool IsValidDate(const std::string &date)
    {
        if (date.size() != 10 || date[4] != '-' || date[7] != '-')
            return false;
        for (std::size_t i = 0; i < date.size(); ++i)
        {
            if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9'))
                return false;
        }

        const int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
                         (date[2] - '0') * 10 + (date[3] - '0');
        const int month = (date[5] - '0') * 10 + (date[6] - '0');
        const int day = (date[8] - '0') * 10 + (date[9] - '0');
        if (year < 1 || month < 1 || month > 12)
            return false;

        const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        const int monthLengths[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return day >= 1 && day <= monthLengths[month - 1];
    }

    long long DateOrdinal(const std::string &date)
    {
        const int yearValue = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
                              (date[2] - '0') * 10 + (date[3] - '0');
        const unsigned month = static_cast<unsigned>((date[5] - '0') * 10 + (date[6] - '0'));
        const unsigned day = static_cast<unsigned>((date[8] - '0') * 10 + (date[9] - '0'));
        const int year = yearValue - (month <= 2);
        const int era = (year >= 0 ? year : year - 399) / 400;
        const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
        const unsigned adjustedMonth = month > 2 ? month - 3 : month + 9;
        const unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + day - 1;
        const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
        return static_cast<long long>(era) * 146097 + dayOfEra;
    }

    bool ReadDate(const std::string &prompt, std::string &date)
    {
        for (;;)
        {
            if (!ReadLine(prompt + " (YYYY-MM-DD): ", date))
                return false;
            if (IsValidDate(date))
                return true;
            std::cout << "Ngay khong hop le. Hay dung dinh dang YYYY-MM-DD.\n";
        }
    }

    std::string Today()
    {
        const std::time_t now = std::time(nullptr);
        std::tm localTime{};
#ifdef _WIN32
        localtime_s(&localTime, &now);
#else
        localtime_r(&now, &localTime);
#endif
        std::ostringstream result;
        result << std::setfill('0') << std::setw(4) << localTime.tm_year + 1900 << '-'
               << std::setw(2) << localTime.tm_mon + 1 << '-'
               << std::setw(2) << localTime.tm_mday;
        return result.str();
    }

    const char *StatusName(BookingStatus status)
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

    bool BlocksRoom(BookingStatus status)
    {
        return status == BookingStatus::Pending || status == BookingStatus::Confirmed;
    }

    bool DatesOverlap(const Booking &booking, const std::string &checkIn, const std::string &checkOut)
    {
        return checkIn < booking.CheckOutDate && booking.CheckInDate < checkOut;
    }

    std::string StayReservedUntil(const SharedData &sharedData, const hotel::data::Stay &stay)
    {
        if (!stay.ActualCheckOut.empty())
            return stay.ActualCheckOut;
        Booking probe;
        probe.ID = stay.BookingID;
        const Booking *booking = sharedData.bookings.find(probe);
        std::string reservedUntil = booking ? booking->CheckOutDate : Today();
        const std::string today = Today();
        if (reservedUntil < today)
            reservedUntil = today;
        return reservedUntil;
    }

    const Customer *FindCustomer(const SharedData &sharedData, const std::string &identifier)
    {
        const Customer *result = nullptr;
        sharedData.customers.traverse(
            [&identifier, &result](const Customer &customer)
            {
                if (customer.ID == identifier || customer.IdentityNumber == identifier)
                    result = &customer;
            });
        return result;
    }

    const Room *FindRoom(const SharedData &sharedData, const RoomKey &key)
    {
        Room probe;
        probe.Floor = key.Floor;
        probe.RoomNumber = key.RoomNumber;
        return sharedData.rooms.find(probe);
    }

    double PriceForRoom(const SharedData &sharedData, const Room &room)
    {
        if (room.PricePerNight > 0.0)
            return room.PricePerNight;
        double price = 0.0;
        sharedData.roomTypes.traverse(
            [&room, &price](const auto &candidate)
            {
                if (candidate.ID == room.RoomTypeID)
                    price = candidate.BasePrice;
            });
        return price;
    }

    bool RoomTypeIsActive(const SharedData &sharedData, const std::string &roomTypeID)
    {
        bool active = false;
        sharedData.roomTypes.traverse(
            [&roomTypeID, &active](const auto &roomType)
            {
                if (roomType.ID == roomTypeID)
                    active = roomType.Active;
            });
        return active;
    }

    structure::SingleLinkedList<RoomKey> AvailableRooms(
        const SharedData &sharedData,
        const std::string &checkIn,
        const std::string &checkOut,
        int minimumCapacity,
        const std::string &excludedBookingID = {})
    {
        structure::SingleLinkedList<RoomKey> available;
        sharedData.rooms.inorder([&](const Room &room)
        {
            const RoomKey key{room.Floor, room.RoomNumber};
            if (!room.Active || !RoomTypeIsActive(sharedData, room.RoomTypeID) ||
                room.Capacity < minimumCapacity ||
                room.Status == RoomStatus::Cleaning ||
                room.Status == RoomStatus::Maintenance ||
                PriceForRoom(sharedData, room) <= 0.0)
            {
                return;
            }

            bool hasConflict = false;
            sharedData.bookings.inorder(
                [&key, &checkIn, &checkOut, &excludedBookingID, &hasConflict](const Booking &booking)
                {
                    if (booking.ID != excludedBookingID && booking.Room == key &&
                        BlocksRoom(booking.Status) && DatesOverlap(booking, checkIn, checkOut))
                        hasConflict = true;
                });
            sharedData.stays.traverse(
                [&sharedData, &key, &checkIn, &checkOut, &hasConflict](const auto &stay)
                {
                    if (stay.Status == StayStatus::Active && stay.Room == key &&
                        checkIn < StayReservedUntil(sharedData, stay) &&
                        stay.ActualCheckIn < checkOut)
                        hasConflict = true;
                });
            if (!hasConflict)
                available.pushBack(key);
        });
        return available;
    }

    void DisplayAvailableRooms(const SharedData &sharedData, const structure::SingleLinkedList<RoomKey> &rooms)
    {
        if (rooms.empty())
        {
            std::cout << "Khong co phong phu hop trong khoang ngay nay.\n";
            return;
        }

        std::cout << "\nPhong kha dung:\n";
        std::cout << "Tang | So phong | Loai | Suc chua | Gia/dem\n";
        rooms.traverse([&](const RoomKey &key)
        {
            const Room *room = FindRoom(sharedData, key);
            if (!room)
                return;
            std::cout << key.Floor << " | " << key.RoomNumber << " | " << room->RoomTypeID
                      << " | " << room->Capacity << " | " << std::fixed << std::setprecision(2)
                      << PriceForRoom(sharedData, *room) << '\n';
        });
        std::cout << std::defaultfloat;
    }

    bool SelectAvailableRoom(
        const SharedData &sharedData,
        const structure::SingleLinkedList<RoomKey> &available,
        RoomKey &selected)
    {
        if (available.empty())
            return false;

        for (;;)
        {
            int floor = 0;
            int number = 0;
            if (!ReadInteger("Nhap tang phong: ", floor) ||
                !ReadInteger("Nhap so phong: ", number))
                return false;
            const RoomKey key{floor, number};
            bool isAvailable = false;
            available.traverse([&key, &isAvailable](const RoomKey &candidate)
            {
                if (candidate == key)
                    isAvailable = true;
            });
            if (isAvailable)
            {
                selected = key;
                return true;
            }
            std::cout << "Phong vua chon khong nam trong danh sach kha dung.\n";
            DisplayAvailableRooms(sharedData, available);
        }
    }

    bool ContainsRoomKey(const structure::SingleLinkedList<RoomKey> &keys, const RoomKey &key)
    {
        bool found = false;
        keys.traverse([&key, &found](const RoomKey &candidate)
        {
            if (candidate == key)
                found = true;
        });
        return found;
    }

    std::string NewBookingID(const BookingList &bookings)
    {
        const std::string date = Today();
        const std::string datePart = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream id;
            id << "BK-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            Booking probe;
            probe.ID = id.str();
            if (!bookings.contains(probe))
                return id.str();
        }
    }

    void DisplayBooking(const SharedData &sharedData, const Booking &booking)
    {
        const Customer *customer = FindCustomer(sharedData, booking.CustomerID);
        std::cout << "Ma booking: " << booking.ID << '\n'
                  << "Khach hang: " << (customer ? customer->FullName : "(khong tim thay)")
                  << " [" << booking.CustomerID << "]\n"
                  << "Phong: tang " << booking.Room.Floor << ", so " << booking.Room.RoomNumber << '\n'
                  << "Ngay dat: " << booking.BookingDate << '\n'
                  << "Nhan phong: " << booking.CheckInDate << '\n'
                  << "Tra phong: " << booking.CheckOutDate << '\n'
                  << "So khach: " << booking.NumberOfGuests << '\n'
                  << "Gia moi dem: " << std::fixed << std::setprecision(2) << booking.PricePerNight << '\n'
                  << "Tong tien phong: " << booking.TotalPrice << '\n'
                  << "Da dat coc: " << booking.DepositPaid << '\n'
                  << "Trang thai: " << StatusName(booking.Status) << '\n';
        if (!booking.CancellationReason.empty())
            std::cout << "Ly do huy: " << booking.CancellationReason << '\n';
        std::cout << std::defaultfloat;
    }

    Booking *FindBooking(BookingList &bookings, const std::string &id)
    {
        Booking probe;
        probe.ID = id;
        return bookings.find(probe);
    }

    std::string Lowercase(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char character)
                       {
                           return static_cast<char>(std::tolower(character));
                       });
        return value;
    }

    bool MatchesSearch(const SharedData &sharedData, const Booking &booking, const std::string &query)
    {
        const Customer *customer = FindCustomer(sharedData, booking.CustomerID);
        std::ostringstream haystack;
        haystack << booking.ID << ' ' << booking.CustomerID << ' '
                 << booking.Room.Floor << ' ' << booking.Room.RoomNumber << ' '
                 << booking.BookingDate << ' ' << booking.CheckInDate << ' '
                 << booking.CheckOutDate << ' ' << StatusName(booking.Status);
        if (customer)
            haystack << ' ' << customer->FullName << ' ' << customer->IdentityNumber;
        return Lowercase(haystack.str()).find(Lowercase(query)) != std::string::npos;
    }
}

void CreateBooking()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    if (sharedData.customers.empty() || sharedData.rooms.empty())
    {
        std::cout << "Can co du lieu khach hang va phong truoc khi tao booking.\n";
        return;
    }

    std::string customerIdentifier;
    if (!ReadLine("Nhap ma khach hang hoac CCCD/ho chieu: ", customerIdentifier))
        return;
    const Customer *customer = FindCustomer(sharedData, customerIdentifier);
    if (!customer || !customer->Active)
    {
        std::cout << "Khach hang khong ton tai hoac da ngung hoat dong.\n";
        return;
    }

    std::string checkIn;
    std::string checkOut;
    if (!ReadDate("Ngay nhan phong", checkIn) || !ReadDate("Ngay tra phong", checkOut))
        return;
    if (checkOut <= checkIn)
    {
        std::cout << "Ngay tra phong phai sau ngay nhan phong.\n";
        return;
    }
    if (checkIn < Today())
    {
        std::cout << "Ngay nhan phong khong the nam trong qua khu.\n";
        return;
    }

    int guests = 0;
    if (!ReadInteger("So luong khach: ", guests))
        return;
    if (guests < 1)
    {
        std::cout << "So khach phai lon hon 0.\n";
        return;
    }

    const auto available = AvailableRooms(sharedData, checkIn, checkOut, guests);
    DisplayAvailableRooms(sharedData, available);
    RoomKey selected;
    if (!SelectAvailableRoom(sharedData, available, selected))
        return;

    const long long nights = DateOrdinal(checkOut) - DateOrdinal(checkIn);
    const Room *selectedRoom = FindRoom(sharedData, selected);
    if (!selectedRoom)
    {
        std::cout << "Khong tim thay phong vua chon.\n";
        return;
    }
    const double nightlyPrice = PriceForRoom(sharedData, *selectedRoom);
    Booking booking;
    booking.ID = NewBookingID(sharedData.bookings);
    booking.CustomerID = customer->ID;
    booking.Room = selected;
    booking.BookingDate = Today();
    booking.CheckInDate = checkIn;
    booking.CheckOutDate = checkOut;
    booking.NumberOfGuests = guests;
    booking.PricePerNight = nightlyPrice;
    booking.TotalPrice = nightlyPrice * static_cast<double>(nights);
    if (!std::isfinite(booking.TotalPrice))
    {
        std::cout << "Tong gia phong vuot gioi han tinh toan.\n";
        return;
    }

    std::cout << "\nThong tin booking du kien:\n";
    DisplayBooking(sharedData, booking);
    bool confirmed = false;
    if (!ReadYesNo("Xac nhan tao booking o trang thai Cho xac nhan?", confirmed) || !confirmed)
    {
        std::cout << "Da huy thao tac tao booking.\n";
        return;
    }

    const auto stillAvailable = AvailableRooms(sharedData, checkIn, checkOut, guests);
    if (!ContainsRoomKey(stillAvailable, selected))
    {
        std::cout << "Phong vua khong con kha dung; booking chua duoc tao.\n";
        return;
    }
    sharedData.bookings.insert(booking);
    std::cout << "Da tao booking " << booking.ID << ". Hay dung muc Xac nhan dat phong de xac nhan.\n";
}

void UpdateBooking()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking can cap nhat: ", id))
        return;
    Booking *booking = FindBooking(sharedData.bookings, id);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    const Customer *customer = FindCustomer(sharedData, booking->CustomerID);
    if (!customer || !customer->Active)
    {
        std::cout << "Khach hang cua booking khong ton tai hoac da ngung hoat dong.\n";
        return;
    }
    if (booking->Status != BookingStatus::Pending)
    {
        std::cout << "Chi booking Cho xac nhan moi duoc cap nhat.\n";
        return;
    }

    DisplayBooking(sharedData, *booking);
    std::string checkIn;
    std::string checkOut;
    if (!ReadDate("Ngay nhan phong moi", checkIn) || !ReadDate("Ngay tra phong moi", checkOut))
        return;
    if (checkOut <= checkIn)
    {
        std::cout << "Ngay tra phong phai sau ngay nhan phong.\n";
        return;
    }
    if (checkIn < Today())
    {
        std::cout << "Ngay nhan phong khong the nam trong qua khu.\n";
        return;
    }
    int guests = 0;
    if (!ReadInteger("So luong khach moi: ", guests))
        return;
    if (guests < 1)
    {
        std::cout << "So khach phai lon hon 0.\n";
        return;
    }

    const auto available = AvailableRooms(sharedData, checkIn, checkOut, guests, id);
    DisplayAvailableRooms(sharedData, available);
    RoomKey selected;
    if (!SelectAvailableRoom(sharedData, available, selected))
        return;

    Booking updated = *booking;
    updated.Room = selected;
    updated.CheckInDate = checkIn;
    updated.CheckOutDate = checkOut;
    updated.NumberOfGuests = guests;
    const Room *selectedRoom = FindRoom(sharedData, selected);
    if (!selectedRoom)
    {
        std::cout << "Khong tim thay phong vua chon.\n";
        return;
    }
    updated.PricePerNight = PriceForRoom(sharedData, *selectedRoom);
    updated.TotalPrice = updated.PricePerNight *
                         static_cast<double>(DateOrdinal(checkOut) - DateOrdinal(checkIn));
    if (!std::isfinite(updated.TotalPrice) || updated.TotalPrice < updated.DepositPaid)
    {
        std::cout << "Tong gia moi khong hop le hoac thap hon tien coc da ghi nhan.\n";
        return;
    }

    std::cout << "\nThong tin sau cap nhat:\n";
    DisplayBooking(sharedData, updated);
    bool confirmed = false;
    if (!ReadYesNo("Luu thay doi?", confirmed) || !confirmed)
    {
        std::cout << "Da huy thao tac cap nhat.\n";
        return;
    }

    const auto stillAvailable = AvailableRooms(sharedData, checkIn, checkOut, guests, id);
    if (!ContainsRoomKey(stillAvailable, selected))
    {
        std::cout << "Phong vua khong con kha dung; booking chua duoc cap nhat.\n";
        return;
    }
    *booking = std::move(updated);
    std::cout << "Da cap nhat booking " << id << ".\n";
}

void ConfirmBooking()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking can xac nhan: ", id))
        return;
    Booking *booking = FindBooking(sharedData.bookings, id);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    if (booking->Status != BookingStatus::Pending)
    {
        std::cout << "Chi booking Cho xac nhan moi co the duoc xac nhan.\n";
        return;
    }
    const Customer *customer = FindCustomer(sharedData, booking->CustomerID);
    if (!customer || !customer->Active)
    {
        std::cout << "Khach hang cua booking khong ton tai hoac da ngung hoat dong.\n";
        return;
    }
    if (booking->CheckOutDate <= Today())
    {
        std::cout << "Booking da qua ngay tra phong, khong the xac nhan.\n";
        return;
    }
    const auto available = AvailableRooms(
        sharedData, booking->CheckInDate, booking->CheckOutDate, booking->NumberOfGuests, id);
    if (!ContainsRoomKey(available, booking->Room))
    {
        std::cout << "Khong the xac nhan: phong khong con kha dung trong khoang ngay da chon.\n";
        return;
    }

    DisplayBooking(sharedData, *booking);
    bool confirmed = false;
    if (!ReadYesNo("Xac nhan chuyen trang thai booking?", confirmed) || !confirmed)
        return;
    booking->Status = BookingStatus::Confirmed;
    std::cout << "Booking " << id << " da duoc xac nhan.\n";
}

void CancelBooking()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking can huy: ", id))
        return;
    Booking *booking = FindBooking(sharedData.bookings, id);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    if (booking->Status != BookingStatus::Pending && booking->Status != BookingStatus::Confirmed)
    {
        std::cout << "Booking o trang thai hien tai khong the huy.\n";
        return;
    }
    DisplayBooking(sharedData, *booking);

    std::string reason;
    if (!ReadLine("Ly do huy: ", reason) || reason.empty())
    {
        std::cout << "Can nhap ly do huy.\n";
        return;
    }
    bool confirmed = false;
    if (!ReadYesNo("Xac nhan huy booking?", confirmed) || !confirmed)
        return;

    booking->Status = BookingStatus::Cancelled;
    booking->CancellationReason = reason;
    std::cout << "Da huy booking. Tien coc dang ghi nhan: " << std::fixed << std::setprecision(2)
              << booking->DepositPaid << ". Viec hoan coc can xu ly theo chinh sach rieng.\n"
              << std::defaultfloat;
}

void SearchBooking()
{
    const SharedData &sharedData = hotel::data::GetSharedData();
    std::string query;
    if (!ReadLine("Nhap ma booking, ma/ten khach, phong hoac ngay can tim: ", query) || query.empty())
        return;

    bool foundAny = false;
    sharedData.bookings.inorder([&](const Booking &booking)
    {
        if (MatchesSearch(sharedData, booking, query))
        {
            std::cout << "\n";
            DisplayBooking(sharedData, booking);
            foundAny = true;
        }
    });
    if (!foundAny)
        std::cout << "Khong tim thay booking phu hop.\n";
}

void DisplayBookingList()
{
    const SharedData &sharedData = hotel::data::GetSharedData();
    std::cout << "Loc trang thai: 0-Tat ca, 1-Cho xac nhan, 2-Da xac nhan, "
                 "3-Da huy, 4-Khong den, 5-Hoan tat\n";
    int filter = 0;
    if (!ReadInteger("Lua chon: ", filter))
        return;
    if (filter < 0 || filter > 5)
    {
        std::cout << "Lua chon loc khong hop le.\n";
        return;
    }

    bool foundAny = false;
    sharedData.bookings.inorder([&](const Booking &booking)
    {
        if (filter != 0 && static_cast<int>(booking.Status) != filter - 1)
            return;
        std::cout << "\n";
        DisplayBooking(sharedData, booking);
        foundAny = true;
    });
    if (!foundAny)
        std::cout << "Khong co booking phu hop.\n";
}

void ViewBookingDetails()
{
    const SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking: ", id))
        return;
    Booking probe;
    probe.ID = id;
    const Booking *found = sharedData.bookings.find(probe);
    if (!found)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    DisplayBooking(sharedData, *found);
}

void CheckRoomAvailability()
{
    const SharedData &sharedData = hotel::data::GetSharedData();
    std::string checkIn;
    std::string checkOut;
    if (!ReadDate("Ngay nhan phong", checkIn) || !ReadDate("Ngay tra phong", checkOut))
        return;
    if (checkOut <= checkIn)
    {
        std::cout << "Ngay tra phong phai sau ngay nhan phong.\n";
        return;
    }

    int minimumCapacity = 0;
    if (!ReadInteger("Suc chua toi thieu (0 de bo qua): ", minimumCapacity))
        return;
    if (minimumCapacity < 0)
    {
        std::cout << "Suc chua toi thieu khong duoc am.\n";
        return;
    }
    const auto available = AvailableRooms(sharedData, checkIn, checkOut, minimumCapacity);
    DisplayAvailableRooms(sharedData, available);
}

void RecordDeposit()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking nhan coc: ", id))
        return;
    Booking *booking = FindBooking(sharedData.bookings, id);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    if (booking->Status != BookingStatus::Confirmed)
    {
        std::cout << "Chi ghi nhan coc cho booking Da xac nhan.\n";
        return;
    }

    const double remaining = booking->TotalPrice - booking->DepositPaid;
    std::cout << "Tong tien: " << std::fixed << std::setprecision(2) << booking->TotalPrice
              << ", da coc: " << booking->DepositPaid << ", con lai: " << remaining << '\n'
              << std::defaultfloat;
    if (remaining <= 0.0)
    {
        std::cout << "Booking da duoc coc du tong tien.\n";
        return;
    }

    double amount = 0.0;
    if (!ReadAmount("So tien coc: ", amount))
        return;
    if (amount <= 0.0 || amount > remaining)
    {
        std::cout << "Tien coc phai lon hon 0 va khong vuot so tien con lai.\n";
        return;
    }
    bool confirmed = false;
    if (!ReadYesNo("Xac nhan ghi nhan tien coc?", confirmed) || !confirmed)
        return;
    booking->DepositPaid += amount;
    std::cout << "Da cap nhat tong tien coc: " << std::fixed << std::setprecision(2)
              << booking->DepositPaid << '\n' << std::defaultfloat;
}

void RecordNoShow()
{
    SharedData &sharedData = hotel::data::GetSharedData();
    std::string id;
    if (!ReadLine("Nhap ma booking khong den: ", id))
        return;
    Booking *booking = FindBooking(sharedData.bookings, id);
    if (!booking)
    {
        std::cout << "Khong tim thay booking.\n";
        return;
    }
    if (booking->Status != BookingStatus::Confirmed)
    {
        std::cout << "Chi booking Da xac nhan moi co the danh dau khong den.\n";
        return;
    }
    if (Today() < booking->CheckInDate)
    {
        std::cout << "Chua den ngay nhan phong; khong the ghi nhan khach khong den.\n";
        return;
    }
    bool alreadyCheckedIn = false;
    sharedData.stays.traverse(
        [&id, &alreadyCheckedIn](const auto &stay)
        {
            if (stay.BookingID == id && !stay.ActualCheckIn.empty())
                alreadyCheckedIn = true;
        });
    if (alreadyCheckedIn)
    {
        std::cout << "Booking da co luot luu tru check-in, khong the danh dau khong den.\n";
        return;
    }

    DisplayBooking(sharedData, *booking);
    bool confirmed = false;
    if (!ReadYesNo("Xac nhan danh dau khach khong den?", confirmed) || !confirmed)
        return;
    booking->Status = BookingStatus::NoShow;
    std::cout << "Da cap nhat booking sang trang thai Khong den. Tien coc (neu co) "
                 "khong tu dong hoan hay khau tru.\n";
}
