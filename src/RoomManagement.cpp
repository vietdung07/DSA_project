#include "function/RoomManagement.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::BookingStatus;
    using hotel::RoomStatus;
    using hotel::StayStatus;
    using hotel::data::Booking;
    using hotel::data::Room;
    using hotel::data::RoomKey;
    using hotel::data::RoomType;
    using hotel::data::SharedData;
    using hotel::data::Stay;

    Room *FindRoom(SharedData &data, const RoomKey &key)
    {
        Room probe;
        probe.Floor = key.Floor;
        probe.RoomNumber = key.RoomNumber;
        return data.rooms.find(probe);
    }

    const Room *FindRoom(const SharedData &data, const RoomKey &key)
    {
        Room probe;
        probe.Floor = key.Floor;
        probe.RoomNumber = key.RoomNumber;
        return data.rooms.find(probe);
    }

    RoomType *FindRoomType(SharedData &data, const std::string &id)
    {
        RoomType *result = nullptr;
        data.roomTypes.traverse([&](RoomType &type)
        {
            if (type.ID == id)
                result = &type;
        });
        return result;
    }

    const RoomType *FindRoomType(const SharedData &data, const std::string &id)
    {
        const RoomType *result = nullptr;
        data.roomTypes.traverse([&](const RoomType &type)
        {
            if (type.ID == id)
                result = &type;
        });
        return result;
    }

    double PriceForRoom(const SharedData &data, const Room &room)
    {
        if (room.PricePerNight > 0.0)
            return room.PricePerNight;
        double result = 0.0;
        data.roomTypes.traverse([&](const RoomType &type)
        {
            if (type.ID == room.RoomTypeID)
                result = type.BasePrice;
        });
        return result;
    }

    const char *StatusName(RoomStatus status)
    {
        switch (status)
        {
        case RoomStatus::Available:
            return "San sang";
        case RoomStatus::Occupied:
            return "Dang co khach";
        case RoomStatus::Reserved:
            return "Da duoc dat";
        case RoomStatus::Cleaning:
            return "Can ve sinh";
        case RoomStatus::Maintenance:
            return "Dang bao tri";
        }
        return "Khong ro";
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
        Booking probe;
        probe.ID = stay.BookingID;
        const Booking *booking = data.bookings.find(probe);
        std::string reservedUntil = booking ? booking->CheckOutDate : hotel::management::Today();
        const std::string today = hotel::management::Today();
        if (reservedUntil < today)
            reservedUntil = today;
        return reservedUntil;
    }

    bool RoomIsAvailable(const SharedData &data, const Room &room,
                         const std::string &checkIn, const std::string &checkOut)
    {
        if (!room.Active || room.Status == RoomStatus::Cleaning || room.Status == RoomStatus::Maintenance)
            return false;
        bool conflict = false;
        data.bookings.inorder([&](const Booking &booking)
        {
            if (booking.Room.Floor == room.Floor && booking.Room.RoomNumber == room.RoomNumber &&
                BookingBlocks(booking.Status) && Overlap(checkIn, checkOut, booking.CheckInDate, booking.CheckOutDate))
                conflict = true;
        });
        data.stays.traverse([&](const Stay &stay)
        {
            if (stay.Status == StayStatus::Active && stay.Room.Floor == room.Floor &&
                stay.Room.RoomNumber == room.RoomNumber &&
                Overlap(checkIn, checkOut, stay.ActualCheckIn, StayReservedUntil(data, stay)))
                conflict = true;
        });
        return !conflict;
    }

    void PrintRoom(const SharedData &data, const Room &room)
    {
        std::cout << "Phong: tang " << room.Floor << ", so " << room.RoomNumber << '\n'
                  << "Loai: " << room.RoomTypeID << '\n'
                  << "Suc chua: " << room.Capacity << '\n'
                  << "Gia/dem: " << std::fixed << std::setprecision(2) << PriceForRoom(data, room) << '\n'
                  << "Trang thai van hanh: " << StatusName(room.Status) << '\n'
                  << "Mo ta: " << room.Description << '\n'
                  << "Khai thac: " << (room.Active ? "Co" : "Khong") << '\n'
                  << std::defaultfloat;
    }

    bool HasActiveStay(const SharedData &data, const RoomKey &key)
    {
        bool result = false;
        data.stays.traverse([&](const Stay &stay)
        {
            if (stay.Status == StayStatus::Active && stay.Room.Floor == key.Floor &&
                stay.Room.RoomNumber == key.RoomNumber)
                result = true;
        });
        return result;
    }

    bool HasFutureBooking(const SharedData &data, const RoomKey &key)
    {
        bool result = false;
        const std::string today = hotel::management::Today();
        data.bookings.inorder([&](const Booking &booking)
        {
            if (booking.Room == key && BookingBlocks(booking.Status) && booking.CheckOutDate >= today)
                result = true;
        });
        return result;
    }

    bool Matches(const SharedData &data, const Room &room, const std::string &query)
    {
        std::ostringstream fields;
        fields << room.Floor << ' ' << room.RoomNumber << ' ' << room.RoomTypeID << ' '
               << room.Capacity << ' ' << StatusName(room.Status) << ' ' << room.Description;
        if (const RoomType *type = FindRoomType(data, room.RoomTypeID))
            fields << ' ' << type->Name;
        return hotel::management::Lowercase(fields.str()).find(
                   hotel::management::Lowercase(query)) != std::string::npos;
    }
}

void AddRoom()
{
    SharedData &data = hotel::data::GetSharedData();
    Room room{};
    if (!hotel::management::ReadInteger("Tang: ", room.Floor) ||
        !hotel::management::ReadInteger("So phong: ", room.RoomNumber))
        return;
    if (room.Floor < 0 || room.RoomNumber < 1)
    {
        std::cout << "Tang phai >= 0 va so phong phai >= 1.\n";
        return;
    }
    if (FindRoom(data, {room.Floor, room.RoomNumber}))
    {
        std::cout << "Dinh danh phong da ton tai.\n";
        return;
    }
    if (data.roomTypes.empty())
    {
        std::cout << "Can tao loai phong truoc.\n";
        return;
    }
    if (!hotel::management::ReadText("Ma loai phong: ", room.RoomTypeID))
        return;
    RoomType *type = FindRoomType(data, room.RoomTypeID);
    if (!type || !type->Active)
    {
        std::cout << "Loai phong khong ton tai hoac da ngung kinh doanh.\n";
        return;
    }
    if (!hotel::management::ReadInteger("Suc chua phong: ", room.Capacity) ||
        !hotel::management::ReadNumber("Gia rieng moi dem (0 de dung gia loai): ", room.PricePerNight) ||
        !hotel::management::ReadText("Mo ta: ", room.Description))
        return;
    if (room.Capacity < 1 || room.PricePerNight < 0.0)
    {
        std::cout << "Suc chua phai >= 1 va gia khong duoc am.\n";
        return;
    }
    room.Status = RoomStatus::Available;
    room.Active = true;
    PrintRoom(data, room);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Them phong?", confirmed) || !confirmed)
        return;
    data.rooms.insert(room);
    std::cout << "Da them phong.\n";
}

void UpdateRoom()
{
    SharedData &data = hotel::data::GetSharedData();
    RoomKey key;
    if (!hotel::management::ReadInteger("Tang: ", key.Floor) ||
        !hotel::management::ReadInteger("So phong: ", key.RoomNumber))
        return;
    Room *room = FindRoom(data, key);
    if (!room)
    {
        std::cout << "Khong tim thay phong.\n";
        return;
    }
    if (!room->Active)
    {
        std::cout << "Phong da ngung khai thac.\n";
        return;
    }
    PrintRoom(data, *room);
    std::cout << "1. Loai phong\n2. Suc chua\n3. Gia rieng\n4. Mo ta\n";
    int choice = 0;
    if (!hotel::management::ReadInteger("Chon truong: ", choice))
        return;
    Room updated = *room;
    if (choice == 1)
    {
        if (!hotel::management::ReadText("Ma loai phong moi: ", updated.RoomTypeID))
            return;
        RoomType *type = FindRoomType(data, updated.RoomTypeID);
        if (!type || !type->Active)
        {
            std::cout << "Loai phong khong ton tai hoac da ngung kinh doanh.\n";
            return;
        }
    }
    else if (choice == 2)
    {
        if (!hotel::management::ReadInteger("Suc chua moi: ", updated.Capacity) || updated.Capacity < 1)
        {
            std::cout << "Suc chua phai >= 1.\n";
            return;
        }
        bool capacityConflict = false;
        data.bookings.inorder([&](const Booking &booking)
        {
            if (booking.Room == key && BookingBlocks(booking.Status) &&
                booking.NumberOfGuests > updated.Capacity &&
                booking.CheckOutDate >= hotel::management::Today())
                capacityConflict = true;
        });
        data.stays.traverse([&](const Stay &stay)
        {
            if (stay.Room == key && stay.Status == StayStatus::Active &&
                stay.GuestIDs.size() > static_cast<std::size_t>(updated.Capacity))
                capacityConflict = true;
        });
        if (capacityConflict)
        {
            std::cout << "Suc chua moi thap hon so khach cua booking/luu tru hien hanh.\n";
            return;
        }
    }
    else if (choice == 3)
    {
        if (!hotel::management::ReadNumber("Gia rieng moi (0 de dung gia loai): ", updated.PricePerNight) ||
            updated.PricePerNight < 0.0)
        {
            std::cout << "Gia khong hop le.\n";
            return;
        }
    }
    else if (choice == 4)
    {
        if (!hotel::management::ReadText("Mo ta moi: ", updated.Description))
            return;
    }
    else
    {
        std::cout << "Lua chon khong hop le.\n";
        return;
    }
    PrintRoom(data, updated);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Luu thay doi?", confirmed) || !confirmed)
        return;
    *room = std::move(updated);
    std::cout << "Da cap nhat phong.\n";
}

void DeactivateRoom()
{
    SharedData &data = hotel::data::GetSharedData();
    RoomKey key;
    if (!hotel::management::ReadInteger("Tang: ", key.Floor) ||
        !hotel::management::ReadInteger("So phong: ", key.RoomNumber))
        return;
    Room *room = FindRoom(data, key);
    if (!room)
    {
        std::cout << "Khong tim thay phong.\n";
        return;
    }
    if (!room->Active)
    {
        std::cout << "Phong da ngung khai thac.\n";
        return;
    }
    if (HasActiveStay(data, key) || HasFutureBooking(data, key))
    {
        std::cout << "Khong the ngung phong khi con luu tru hoac booking hieu luc.\n";
        return;
    }
    PrintRoom(data, *room);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Ngung khai thac phong?", confirmed) || !confirmed)
        return;
    room->Active = false;
    room->Status = RoomStatus::Available;
    std::cout << "Da ngung khai thac phong; lich su dat phong duoc giu lai.\n";
}

void SearchRoom()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Nhap tang, so phong, loai, trang thai hoac mo ta: ", query) ||
        query.empty())
        return;
    bool found = false;
    data.rooms.inorder([&](const Room &room)
    {
        if (Matches(data, room, query))
        {
            std::cout << '\n';
            PrintRoom(data, room);
            found = true;
        }
    });
    if (!found)
        std::cout << "Khong tim thay phong.\n";
}

void DisplayRoomList()
{
    const SharedData &data = hotel::data::GetSharedData();
    int filter = 0;
    std::cout << "0. Tat ca\n1. Dang khai thac\n2. Da ngung khai thac\n";
    if (!hotel::management::ReadInteger("Loc: ", filter) || filter < 0 || filter > 2)
    {
        std::cout << "Lua chon loc khong hop le.\n";
        return;
    }
    bool found = false;
    data.rooms.inorder([&](const Room &room)
    {
        if ((filter == 1 && !room.Active) || (filter == 2 && room.Active))
            return;
        std::cout << '\n';
        PrintRoom(data, room);
        found = true;
    });
    if (!found)
        std::cout << "Danh sach phong trong.\n";
}

void ViewRoomDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    RoomKey key;
    if (!hotel::management::ReadInteger("Tang: ", key.Floor) ||
        !hotel::management::ReadInteger("So phong: ", key.RoomNumber))
        return;
    const Room *room = FindRoom(data, key);
    if (!room)
    {
        std::cout << "Khong tim thay phong.\n";
        return;
    }
    PrintRoom(data, *room);
    data.bookings.inorder([&](const Booking &booking)
    {
        if (booking.Room == key && BookingBlocks(booking.Status))
            std::cout << "Booking: " << booking.ID << " | " << booking.CheckInDate
                      << " -> " << booking.CheckOutDate << '\n';
    });
    data.stays.traverse([&](const Stay &stay)
    {
        if (stay.Room == key && stay.Status == StayStatus::Active)
            std::cout << "Luu tru dang mo: " << stay.ID << " | khach " << stay.CustomerID << '\n';
    });
}

void CheckRoomStatus()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string checkIn;
    std::string checkOut;
    if (!hotel::management::ReadDate("Ngay nhan phong", checkIn) ||
        !hotel::management::ReadDate("Ngay tra phong", checkOut))
        return;
    if (checkOut <= checkIn)
    {
        std::cout << "Ngay tra phong phai sau ngay nhan.\n";
        return;
    }
    std::string roomTypeID;
    if (!hotel::management::ReadText("Ma loai phong (de trong de bo qua): ", roomTypeID))
        return;
    int capacity = 0;
    if (!hotel::management::ReadInteger("Suc chua toi thieu (0 de bo qua): ", capacity) || capacity < 0)
    {
        std::cout << "Suc chua khong hop le.\n";
        return;
    }
    bool found = false;
    data.rooms.inorder([&](const Room &room)
    {
        if (roomTypeID.size() > 0 && room.RoomTypeID != roomTypeID)
            return;
        if (room.Capacity < capacity)
            return;
        std::cout << room.Floor << '-' << room.RoomNumber << " | " << room.RoomTypeID
                  << " | " << (RoomIsAvailable(data, room, checkIn, checkOut) ? "Trong" : "Khong kha dung")
                  << " | van hanh: " << StatusName(room.Status) << '\n';
        found = true;
    });
    if (!found)
        std::cout << "Khong co phong khop tieu chi.\n";
}

void ViewRoomUsageHistory()
{
    const SharedData &data = hotel::data::GetSharedData();
    RoomKey key;
    if (!hotel::management::ReadInteger("Tang: ", key.Floor) ||
        !hotel::management::ReadInteger("So phong: ", key.RoomNumber))
        return;
    if (!FindRoom(data, key))
    {
        std::cout << "Khong tim thay phong.\n";
        return;
    }
    std::string from;
    std::string to;
    if (!hotel::management::ReadDate("Tu ngay", from) || !hotel::management::ReadDate("Den ngay", to) ||
        to < from)
    {
        std::cout << "Khoang ngay khong hop le.\n";
        return;
    }
    bool found = false;
    data.bookings.inorder([&](const Booking &booking)
    {
        if (booking.Room == key && Overlap(from, to, booking.CheckInDate, booking.CheckOutDate))
        {
            std::cout << "Booking " << booking.ID << " | " << booking.CheckInDate << " -> "
                      << booking.CheckOutDate << " | " << static_cast<int>(booking.Status) << '\n';
            found = true;
        }
    });
    data.stays.traverse([&](const Stay &stay)
    {
        if (stay.Room == key && Overlap(from, to, stay.ActualCheckIn,
                                        stay.ActualCheckOut.empty() ? hotel::management::Today() : stay.ActualCheckOut))
        {
            std::cout << "Stay " << stay.ID << " | " << stay.ActualCheckIn << " -> "
                      << (stay.ActualCheckOut.empty() ? "Dang o" : stay.ActualCheckOut) << '\n';
            found = true;
        }
    });
    if (!found)
        std::cout << "Khong co lich su su dung trong khoang nay.\n";
}

void UpdateRoomOperationStatus()
{
    SharedData &data = hotel::data::GetSharedData();
    RoomKey key;
    if (!hotel::management::ReadInteger("Tang: ", key.Floor) ||
        !hotel::management::ReadInteger("So phong: ", key.RoomNumber))
        return;
    Room *room = FindRoom(data, key);
    if (!room || !room->Active)
    {
        std::cout << "Khong tim thay phong dang khai thac.\n";
        return;
    }
    PrintRoom(data, *room);
    std::cout << "1. San sang\n2. Can ve sinh\n3. Bao tri\n";
    int choice = 0;
    if (!hotel::management::ReadInteger("Trang thai moi: ", choice) || choice < 1 || choice > 3)
    {
        std::cout << "Lua chon trang thai khong hop le.\n";
        return;
    }
    if (HasActiveStay(data, key))
    {
        std::cout << "Khong the thay doi trang thai phong khi con stay dang hoat dong.\n";
        return;
    }
    RoomStatus next = choice == 1 ? RoomStatus::Available :
                      (choice == 2 ? RoomStatus::Cleaning : RoomStatus::Maintenance);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Cap nhat trang thai van hanh?", confirmed) || !confirmed)
        return;
    room->Status = next;
    std::cout << "Da cap nhat trang thai phong: " << StatusName(next) << ".\n";
}
