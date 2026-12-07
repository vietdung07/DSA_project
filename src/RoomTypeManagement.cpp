#include "function/RoomTypeManagement.hpp"

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    using hotel::data::Room;
    using hotel::data::RoomType;
    using hotel::data::SharedData;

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

    std::string NewRoomTypeID(const SharedData &data)
    {
        const std::string today = hotel::management::Today();
        const std::string datePart = today.substr(0, 4) + today.substr(5, 2) + today.substr(8, 2);
        for (std::size_t sequence = 1;; ++sequence)
        {
            std::ostringstream candidate;
            candidate << "RT-" << datePart << '-' << std::setfill('0') << std::setw(4) << sequence;
            if (!FindRoomType(data, candidate.str()))
                return candidate.str();
        }
    }

    void PrintRoomType(const RoomType &type)
    {
        std::cout << "Ma loai: " << type.ID << '\n'
                  << "Ten: " << type.Name << '\n'
                  << "Suc chua tieu chuan: " << type.Capacity << '\n'
                  << "Gia co ban/dem: " << std::fixed << std::setprecision(2) << type.BasePrice << '\n'
                  << "Mo ta/tien nghi: " << type.Description << '\n'
                  << "Trang thai: " << (type.Active ? "Dang kinh doanh" : "Da ngung") << '\n'
                  << std::defaultfloat;
    }

    bool TypeMatches(const RoomType &type, const std::string &query)
    {
        const std::string fields = type.ID + " " + type.Name + " " + type.Description;
        return hotel::management::Lowercase(fields).find(
                   hotel::management::Lowercase(query)) != std::string::npos;
    }
}

void AddRoomType()
{
    SharedData &data = hotel::data::GetSharedData();
    RoomType type{};
    if (!hotel::management::ReadText("Ten loai phong: ", type.Name) || type.Name.empty() ||
        !hotel::management::ReadInteger("Suc chua tieu chuan: ", type.Capacity) ||
        !hotel::management::ReadNumber("Gia co ban moi dem: ", type.BasePrice) ||
        !hotel::management::ReadText("Mo ta/tien nghi: ", type.Description))
        return;
    if (type.Capacity < 1 || type.BasePrice <= 0.0)
    {
        std::cout << "Suc chua phai >= 1 va gia co ban phai > 0.\n";
        return;
    }
    type.ID = NewRoomTypeID(data);
    type.Active = true;
    PrintRoomType(type);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Them loai phong?", confirmed) || !confirmed)
        return;
    data.roomTypes.pushBack(type);
    std::cout << "Da them loai phong " << type.ID << ".\n";
}

void UpdateRoomType()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma loai phong: ", id))
        return;
    RoomType *type = FindRoomType(data, id);
    if (!type)
    {
        std::cout << "Khong tim thay loai phong.\n";
        return;
    }
    if (!type->Active)
    {
        std::cout << "Loai phong da ngung kinh doanh.\n";
        return;
    }
    PrintRoomType(*type);
    std::cout << "1. Ten\n2. Suc chua tieu chuan\n3. Gia co ban\n4. Mo ta/tien nghi\n";
    int choice = 0;
    if (!hotel::management::ReadInteger("Chon truong: ", choice))
        return;
    RoomType updated = *type;
    switch (choice)
    {
    case 1:
        if (!hotel::management::ReadText("Ten moi: ", updated.Name) || updated.Name.empty())
            return;
        break;
    case 2:
        if (!hotel::management::ReadInteger("Suc chua moi: ", updated.Capacity) || updated.Capacity < 1)
        {
            std::cout << "Suc chua phai >= 1.\n";
            return;
        }
        break;
    case 3:
        if (!hotel::management::ReadNumber("Gia co ban moi: ", updated.BasePrice) || updated.BasePrice <= 0.0)
        {
            std::cout << "Gia co ban phai > 0.\n";
            return;
        }
        break;
    case 4:
        if (!hotel::management::ReadText("Mo ta/tien nghi moi: ", updated.Description))
            return;
        break;
    default:
        std::cout << "Lua chon khong hop le.\n";
        return;
    }
    PrintRoomType(updated);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Luu thay doi?", confirmed) || !confirmed)
        return;
    *type = std::move(updated);
    std::cout << "Da cap nhat loai phong.\n";
}

void DeactivateRoomType()
{
    SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma loai phong: ", id))
        return;
    RoomType *type = FindRoomType(data, id);
    if (!type)
    {
        std::cout << "Khong tim thay loai phong.\n";
        return;
    }
    if (!type->Active)
    {
        std::cout << "Loai phong da ngung kinh doanh.\n";
        return;
    }
    bool hasActiveRoom = false;
    data.rooms.inorder([&](const Room &room)
    {
        if (room.RoomTypeID == id && room.Active)
            hasActiveRoom = true;
    });
    if (hasActiveRoom)
    {
        std::cout << "Khong the ngung loai phong khi van con phong dang khai thac thuoc loai nay.\n";
        return;
    }
    PrintRoomType(*type);
    bool confirmed = false;
    if (!hotel::management::ReadConfirmation("Ngung kinh doanh loai phong?", confirmed) || !confirmed)
        return;
    type->Active = false;
    std::cout << "Da ngung kinh doanh loai phong; lich su duoc giu lai.\n";
}

void SearchRoomType()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string query;
    if (!hotel::management::ReadText("Nhap ma, ten hoac mo ta: ", query) || query.empty())
        return;
    bool found = false;
    data.roomTypes.traverse([&](const RoomType &type)
    {
        if (TypeMatches(type, query))
        {
            std::cout << '\n';
            PrintRoomType(type);
            found = true;
        }
    });
    if (!found)
        std::cout << "Khong tim thay loai phong.\n";
}

void DisplayRoomTypeList()
{
    const SharedData &data = hotel::data::GetSharedData();
    int filter = 0;
    std::cout << "1. Dang kinh doanh\n2. Da ngung\n0. Tat ca\n";
    if (!hotel::management::ReadInteger("Loc: ", filter) || filter < 0 || filter > 2)
    {
        std::cout << "Lua chon loc khong hop le.\n";
        return;
    }
    bool found = false;
    data.roomTypes.traverse([&](const RoomType &type)
    {
        if ((filter == 1 && !type.Active) || (filter == 2 && type.Active))
            return;
        std::cout << '\n';
        PrintRoomType(type);
        found = true;
    });
    if (!found)
        std::cout << "Danh sach loai phong trong.\n";
}

void ViewRoomTypeDetails()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma loai phong: ", id))
        return;
    const RoomType *type = FindRoomType(data, id);
    if (!type)
    {
        std::cout << "Khong tim thay loai phong.\n";
        return;
    }
    PrintRoomType(*type);
    std::cout << "Cac phong thuoc loai:\n";
    data.rooms.inorder([&](const Room &room)
    {
        if (room.RoomTypeID == id)
            std::cout << room.Floor << '-' << room.RoomNumber << " | suc chua "
                      << room.Capacity << " | " << (room.Active ? "Dang khai thac" : "Da ngung") << '\n';
    });
}

void DisplayRoomsByRoomType()
{
    const SharedData &data = hotel::data::GetSharedData();
    std::string id;
    if (!hotel::management::ReadText("Ma loai phong: ", id))
        return;
    if (!FindRoomType(data, id))
    {
        std::cout << "Khong tim thay loai phong.\n";
        return;
    }
    bool found = false;
    data.rooms.inorder([&](const Room &room)
    {
        if (room.RoomTypeID == id)
        {
            std::cout << room.Floor << '-' << room.RoomNumber << " | suc chua " << room.Capacity
                      << " | gia/dem " << std::fixed << std::setprecision(2) << room.PricePerNight
                      << " | " << (room.Active ? "Dang khai thac" : "Da ngung") << '\n';
            found = true;
        }
    });
    std::cout << std::defaultfloat;
    if (!found)
        std::cout << "Loai phong chua co phong nao.\n";
}

void ViewRoomTypePriceList()
{
    const SharedData &data = hotel::data::GetSharedData();
    bool found = false;
    data.roomTypes.traverse([&](const RoomType &type)
    {
        if (type.Active)
        {
            std::cout << type.ID << " | " << type.Name << " | suc chua " << type.Capacity
                      << " | " << std::fixed << std::setprecision(2) << type.BasePrice << "/dem\n";
            found = true;
        }
    });
    std::cout << std::defaultfloat;
    if (!found)
        std::cout << "Khong co loai phong dang kinh doanh.\n";
}
