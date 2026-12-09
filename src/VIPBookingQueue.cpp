#include "function/VIPBookingQueue.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"
#include "DSA/Structure/PriorityQueue.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::BookingStatus;
    using hotel::RoomStatus;
    using hotel::VIPRequestStatus;
    using hotel::data::Booking;
    using hotel::data::Customer;
    using hotel::data::Room;
    using hotel::data::RoomKey;
    using hotel::data::SharedData;
    using hotel::data::VIPBookingRequest;

    struct QueueEntry
    {
        int Priority = 3;
        std::string RequestDate;
        std::string ID;

        bool operator<(const QueueEntry &other) const
        {
            if (Priority != other.Priority)
                return Priority > other.Priority;
            if (RequestDate != other.RequestDate)
                return RequestDate > other.RequestDate;
            return ID > other.ID;
        }
    };

    VIPBookingRequest *FindRequest(SharedData &data, const std::string &id)
    {
        VIPBookingRequest *result = nullptr;
        data.vipBookingRequests.traverse([&](VIPBookingRequest &request)
        {
            if (request.ID == id)
                result = &request;
        });
        return result;
    }

    const VIPBookingRequest *FindRequest(const SharedData &data, const std::string &id)
    {
        const VIPBookingRequest *result = nullptr;
        data.vipBookingRequests.traverse([&](const VIPBookingRequest &request)
        {
            if (request.ID == id)
                result = &request;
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
            if (type.ID == room.RoomTypeID && type.Active)
                result = type.BasePrice;
        });
        return result;
    }

    bool BlocksRoom(BookingStatus status)
    {
        return status == BookingStatus::Pending || status == BookingStatus::Confirmed;
    }

    std::string StayReservedUntil(const SharedData &data, const hotel::data::Stay &stay)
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

    bool Available(const SharedData &data, const Room &room, const VIPBookingRequest &request)
    {
        if (!room.Active || room.Capacity < request.NumberOfGuests ||
            room.Status == RoomStatus::Cleaning || room.Status == RoomStatus::Maintenance ||
            PriceForRoom(data, room) <= 0.0)
            return false;
        bool conflict = false;
        data.bookings.inorder([&](const Booking &booking)
        {
            if (booking.Room.Floor == room.Floor && booking.Room.RoomNumber == room.RoomNumber &&
                BlocksRoom(booking.Status) &&
                request.CheckInDate < booking.CheckOutDate &&
                booking.CheckInDate < request.CheckOutDate)
                conflict = true;
        });
        data.stays.traverse([&](const auto &stay)
        {
            if (stay.Status == hotel::StayStatus::Active &&
                stay.Room.Floor == room.Floor && stay.Room.RoomNumber == room.RoomNumber &&
                request.CheckInDate < StayReservedUntil(data, stay) &&
                stay.ActualCheckIn < request.CheckOutDate)
                conflict = true;
        });
        return !conflict;
    }

    std::string NewBookingID(const SharedData &data)
    {
        const std::string today = hotel::management::Today();
        const std::string datePart = today.substr(0, 4) + today.substr(5, 2) + today.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "BK-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            Booking probe;
            probe.ID = candidate.str();
            if (!data.bookings.contains(probe))
                return candidate.str();
        }
    }

    const char *StatusName(VIPRequestStatus status)
    {
        switch (status)
        {
        case VIPRequestStatus::Pending:
            return "Cho xu ly";
        case VIPRequestStatus::Approved:
            return "Da duyet";
        case VIPRequestStatus::Cancelled:
            return "Da huy";
        case VIPRequestStatus::Rejected:
            return "Tu choi";
        }
        return "Khong ro";
    }

    void PrintRequest(const SharedData &data, const VIPBookingRequest &request)
    {
        const Customer *customer = FindCustomer(data, request.CustomerID);
        std::cout << "Ma yeu cau: " << request.ID << '\n'
                  << "Khach: " << (customer ? customer->FullName : request.CustomerID)
                  << " [" << request.CustomerID << "]\n"
                  << "Khoang ngay: " << request.CheckInDate << " -> " << request.CheckOutDate << '\n'
                  << "So khach: " << request.NumberOfGuests << '\n'
                  << "Muc uu tien: " << request.Priority << " (1 cao nhat)\n";
        if (request.Room.Floor != 0 || request.Room.RoomNumber != 0)
            std::cout << "Phong yeu cau: " << request.Room.Floor << '-' << request.Room.RoomNumber << '\n';
        else
            std::cout << "Phong yeu cau: bat ky\n";
        std::cout << "Yeu cau dac biet: " << request.SpecialRequirements << '\n'
                  << "Trang thai: " << StatusName(request.Status) << '\n';
        if (!request.ApprovedBy.empty())
            std::cout << "Nguoi duyet: " << request.ApprovedBy << '\n';
        if (!request.ProcessingNote.empty())
            std::cout << "Ghi chu: " << request.ProcessingNote << '\n';
    }

    structure::PriorityQueue<QueueEntry> BuildQueue(const SharedData &data)
    {
        structure::PriorityQueue<QueueEntry> queue;
        data.vipBookingRequests.traverse([&](const VIPBookingRequest &request)
        {
            if (request.Status == VIPRequestStatus::Pending)
                queue.push(QueueEntry{request.Priority, request.RequestDate, request.ID});
        });
        return queue;
    }
}

void EnqueueVIPBookingRequest()
{
    SharedData &data = hotel::data::GetSharedData();
    VIPBookingRequest request{};
    std::string customerIdentifier;
    if (!hotel::management::ReadText("Ma khach/CCCD: ", customerIdentifier))
        return;
    const Customer *customer = FindCustomer(data, customerIdentifier);
    if (!customer || !customer->Active)
    {
        std::cout << "Khach hang khong ton tai hoac da ngung hoat dong.\n";
        return;
    }
    request.CustomerID = customer->ID;
    if (!hotel::management::ReadDate("Ngay nhan phong", request.CheckInDate) ||
        !hotel::management::ReadDate("Ngay tra phong", request.CheckOutDate))
        return;
    if (request.CheckInDate < hotel::management::Today() ||
        request.CheckOutDate <= request.CheckInDate)
    {
        std::cout << "Khoang ngay yeu cau khong hop le.\n";
        return;
    }
    if (!hotel::management::ReadInteger("So khach: ", request.NumberOfGuests) ||
        request.NumberOfGuests < 1 ||
        !hotel::management::ReadInteger("Muc uu tien (1 cao nhat, 5 thap nhat): ", request.Priority) ||
        request.Priority < 1 || request.Priority > 5)
    {
        std::cout << "So khach hoac muc uu tien khong hop le.\n";
        return;
    }
    int floor = 0;
    int roomNumber = 0;
    if (!hotel::management::ReadInteger("Tang phong mong muon (0 neu bat ky): ", floor) ||
        !hotel::management::ReadInteger("So phong mong muon (0 neu bat ky): ", roomNumber))
        return;
    if (floor < 0 || roomNumber < 0 || ((floor == 0) != (roomNumber == 0)))
    {
        std::cout << "Phong mong muon phai de ca tang va so phong bang 0, hoac nhap ca hai.\n";
        return;
    }
    if (floor != 0)
    {
        request.Room = {floor, roomNumber};
        const Room *room = FindRoom(data, request.Room);
        if (!room || !room->Active || room->Capacity < request.NumberOfGuests)
        {
            std::cout << "Phong mong muon khong ton tai, khong hoat dong hoac khong du suc chua.\n";
            return;
        }
    }
    if (!hotel::management::ReadText("Yeu cau dac biet: ", request.SpecialRequirements))
        return;
    request.ID = "VIP-" + hotel::management::Today();
    for (std::size_t suffix = 1;; ++suffix)
    {
        const std::string candidate = request.ID + "-" + std::to_string(suffix);
        if (!FindRequest(data, candidate))
        {
            request.ID = candidate;
            break;
        }
    }
    request.RequestDate = hotel::management::Today();
    request.Status = VIPRequestStatus::Pending;
    PrintRequest(data, request);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Them vao hang doi VIP?", confirmed) || !confirmed)
        return;
    data.vipBookingRequests.pushBack(request);
    std::cout << "Da them yeu cau " << request.ID << " vao hang doi.\n";
}

void DisplayVIPBookingQueue()
{
    const SharedData &data = hotel::data::GetSharedData();
    structure::PriorityQueue<QueueEntry> queue = BuildQueue(data);
    if (queue.empty())
    {
        std::cout << "Hang doi VIP dang trong.\n";
        return;
    }
    std::cout << "Thu tu uu tien (1 cao nhat; cung muc uu tien xu ly yeu cau den truoc):\n";
    while (!queue.empty())
    {
        const QueueEntry entry = queue.top();
        queue.pop();
        const VIPBookingRequest *request = FindRequest(data, entry.ID);
        if (request)
        {
            std::cout << '\n';
            PrintRequest(data, *request);
        }
    }
}

void ProcessHighestPriorityRequest()
{
    SharedData &data = hotel::data::GetSharedData();
    structure::PriorityQueue<QueueEntry> queue = BuildQueue(data);
    if (queue.empty())
    {
        std::cout << "Khong co yeu cau VIP dang cho.\n";
        return;
    }
    while (!queue.empty())
    {
        const QueueEntry entry = queue.top();
        queue.pop();
        VIPBookingRequest *request = FindRequest(data, entry.ID);
        if (!request || request->Status != VIPRequestStatus::Pending)
            continue;
        const std::string today = hotel::management::Today();
        if (request->CheckInDate < today || request->CheckOutDate <= today)
        {
            request->Status = VIPRequestStatus::Rejected;
            request->ProcessingNote = "Yeu cau VIP da het han; khong tao booking qua ngay.";
            std::cout << "Tu choi yeu cau VIP " << request->ID << " da het han.\n";
            continue;
        }
        const Customer *customer = FindCustomer(data, request->CustomerID);
        if (!customer || !customer->Active)
        {
            request->Status = VIPRequestStatus::Rejected;
            request->ProcessingNote = "Khach hang khong ton tai hoac da ngung hoat dong.";
            continue;
        }

        Room *selected = nullptr;
        if (request->Room.Floor != 0 || request->Room.RoomNumber != 0)
        {
            Room *preferred = FindRoom(data, request->Room);
            if (preferred && Available(data, *preferred, *request))
                selected = preferred;
        }
        else
        {
            data.rooms.inorder([&](Room &room)
            {
                if (!selected && Available(data, room, *request))
                    selected = &room;
            });
        }
        if (!selected)
        {
            request->ProcessingNote = "Chua co phong phu hop; yeu cau van duoc giu trong hang doi.";
            std::cout << "Yeu cau " << request->ID << " chua xu ly duoc; khong co phong kha dung.\n";
            continue;
        }

        const double nightlyPrice = PriceForRoom(data, *selected);
        const double total = nightlyPrice * static_cast<double>(
            hotel::management::NightsBetween(request->CheckInDate, request->CheckOutDate));
        if (!std::isfinite(total))
        {
            request->ProcessingNote = "Tong gia phong vuot gioi han tinh toan.";
            std::cout << request->ProcessingNote << '\n';
            continue;
        }
        Booking booking{};
        booking.ID = NewBookingID(data);
        booking.CustomerID = request->CustomerID;
        booking.Room = request->Room.Floor == 0 ? RoomKey{selected->Floor, selected->RoomNumber} : request->Room;
        booking.BookingDate = hotel::management::Today();
        booking.CheckInDate = request->CheckInDate;
        booking.CheckOutDate = request->CheckOutDate;
        booking.NumberOfGuests = request->NumberOfGuests;
        booking.PricePerNight = nightlyPrice;
        booking.TotalPrice = total;
        booking.Status = BookingStatus::Confirmed;

        std::cout << "Yeu cau duoc xep phong " << selected->Floor << '-' << selected->RoomNumber
                  << " | tong tien " << std::fixed << std::setprecision(2) << total << '\n'
                  << std::defaultfloat;
        bool confirmed = false;
        if (!hotel::management::ReadConfirmation("Duyet va tao booking?", confirmed) || !confirmed)
            return;
        Booking probe;
        probe.ID = booking.ID;
        if (data.bookings.contains(probe))
        {
            std::cout << "Ma booking bi trung; yeu cau van dang cho.\n";
            return;
        }
        data.bookings.insert(booking);
        request->Room = booking.Room;
        request->Status = VIPRequestStatus::Approved;
        request->ApprovedBy = "Operator";
        request->ProcessingNote = "Da tao booking " + booking.ID;
        std::cout << "Da duyet yeu cau " << request->ID << ", tao booking "
                  << booking.ID << ".\n";
        return;
    }
    std::cout << "Khong co yeu cau nao co the xu ly luc nay.\n";
}

void CancelVIPBookingRequest()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma yeu cau VIP: ", id))
        return;
    VIPBookingRequest *request = FindRequest(data, id);
    if (!request)
    {
        std::cout << "Khong tim thay yeu cau VIP.\n";
        return;
    }
    if (request->Status != VIPRequestStatus::Pending)
    {
        std::cout << "Chi yeu cau dang cho moi co the huy.\n";
        return;
    }
    std::string reason;
    if (!hotel::management::ReadText("Ly do huy: ", reason) || reason.empty())
    {
        std::cout << "Can nhap ly do huy.\n";
        return;
    }
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Xac nhan huy yeu cau?", confirmed) || !confirmed)
        return;
    request->Status = VIPRequestStatus::Cancelled;
    request->ProcessingNote = reason;
    std::cout << "Da huy yeu cau VIP.\n";
}

void ViewNextVIPBookingRequest()
{
    const SharedData &data = hotel::data::GetSharedData();
    structure::PriorityQueue<QueueEntry> queue = BuildQueue(data);
    if (queue.empty())
    {
        std::cout << "Khong co yeu cau dang cho.\n";
        return;
    }
    const QueueEntry entry = queue.top();
    const VIPBookingRequest *request = FindRequest(data, entry.ID);
    if (request)
        PrintRequest(data, *request);
}
