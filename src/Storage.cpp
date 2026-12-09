#include "data/Storage.hpp"
#include "data/ManagementHelpers.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

namespace hotel
{
    namespace storage
    {
        namespace
        {
            std::filesystem::path DataFile(const std::string &filename)
            {
                const std::filesystem::path localData("data");
                if (std::filesystem::is_directory(localData))
                    return localData / filename;
                const std::filesystem::path parentData("../data");
                if (std::filesystem::is_directory(parentData))
                    return parentData / filename;
                return localData / filename;
            }

            bool FinishRecord(std::istringstream &record)
            {
                record >> std::ws;
                return record.eof();
            }

            bool ReadOptionalActive(std::istringstream &record, bool &active)
            {
                record >> std::ws;
                if (record.eof())
                {
                    active = true;
                    return true;
                }

                int value = 0;
                if (!(record >> value) || (value != 0 && value != 1))
                    return false;
                active = value == 1;
                return FinishRecord(record);
            }

            bool OpenInput(const std::string &filename, std::ifstream &file, std::string &error)
            {
                const auto path = DataFile(filename);
                file.open(path);
                if (!file)
                {
                    error = "Khong the mo file du lieu: " + path.string();
                    return false;
                }
                return true;
            }

            bool OpenOutput(const std::string &filename, std::ofstream &file, std::string &error)
            {
                const auto path = DataFile(filename);
                file.open(path, std::ios::trunc);
                if (!file)
                {
                    error = "Khong the ghi file du lieu: " + path.string();
                    return false;
                }
                return true;
            }

            bool ParseRoomStatus(const std::string &value, RoomStatus &status)
            {
                if (value == "Available")
                    status = RoomStatus::Available;
                else if (value == "Occupied")
                    status = RoomStatus::Occupied;
                else if (value == "Reserved")
                    status = RoomStatus::Reserved;
                else if (value == "Cleaning")
                    status = RoomStatus::Cleaning;
                else if (value == "Maintenance")
                    status = RoomStatus::Maintenance;
                else
                    return false;
                return true;
            }

            const char *RoomStatusName(RoomStatus status)
            {
                switch (status)
                {
                case RoomStatus::Available:
                    return "Available";
                case RoomStatus::Occupied:
                    return "Occupied";
                case RoomStatus::Reserved:
                    return "Reserved";
                case RoomStatus::Cleaning:
                    return "Cleaning";
                case RoomStatus::Maintenance:
                    return "Maintenance";
                }
                return "Available";
            }

            bool ParseBookingStatus(const std::string &value, BookingStatus &status)
            {
                if (value == "Pending")
                    status = BookingStatus::Pending;
                else if (value == "Confirmed")
                    status = BookingStatus::Confirmed;
                else if (value == "Cancelled")
                    status = BookingStatus::Cancelled;
                else if (value == "NoShow")
                    status = BookingStatus::NoShow;
                else if (value == "Completed")
                    status = BookingStatus::Completed;
                else
                    return false;
                return true;
            }

            const char *BookingStatusName(BookingStatus status)
            {
                switch (status)
                {
                case BookingStatus::Pending:
                    return "Pending";
                case BookingStatus::Confirmed:
                    return "Confirmed";
                case BookingStatus::Cancelled:
                    return "Cancelled";
                case BookingStatus::NoShow:
                    return "NoShow";
                case BookingStatus::Completed:
                    return "Completed";
                }
                return "Pending";
            }

            bool ParseStayStatus(const std::string &value, StayStatus &status)
            {
                if (value == "Active")
                    status = StayStatus::Active;
                else if (value == "Completed")
                    status = StayStatus::Completed;
                else
                    return false;
                return true;
            }

            const char *StayStatusName(StayStatus status)
            {
                return status == StayStatus::Active ? "Active" : "Completed";
            }

            bool ParseInvoiceStatus(const std::string &value, InvoiceStatus &status)
            {
                if (value == "Unpaid")
                    status = InvoiceStatus::Unpaid;
                else if (value == "PartiallyPaid")
                    status = InvoiceStatus::PartiallyPaid;
                else if (value == "Paid")
                    status = InvoiceStatus::Paid;
                else if (value == "Cancelled")
                    status = InvoiceStatus::Cancelled;
                else
                    return false;
                return true;
            }

            const char *InvoiceStatusName(InvoiceStatus status)
            {
                switch (status)
                {
                case InvoiceStatus::Unpaid:
                    return "Unpaid";
                case InvoiceStatus::PartiallyPaid:
                    return "PartiallyPaid";
                case InvoiceStatus::Paid:
                    return "Paid";
                case InvoiceStatus::Cancelled:
                    return "Cancelled";
                }
                return "Unpaid";
            }

            bool ParsePaymentType(const std::string &value, PaymentType &type)
            {
                if (value == "Charge")
                    type = PaymentType::Charge;
                else if (value == "Refund")
                    type = PaymentType::Refund;
                else
                    return false;
                return true;
            }

            const char *PaymentTypeName(PaymentType type)
            {
                return type == PaymentType::Charge ? "Charge" : "Refund";
            }

            bool ParseVIPStatus(const std::string &value, VIPRequestStatus &status)
            {
                if (value == "Pending")
                    status = VIPRequestStatus::Pending;
                else if (value == "Approved")
                    status = VIPRequestStatus::Approved;
                else if (value == "Cancelled")
                    status = VIPRequestStatus::Cancelled;
                else if (value == "Rejected")
                    status = VIPRequestStatus::Rejected;
                else
                    return false;
                return true;
            }

            const char *VIPStatusName(VIPRequestStatus status)
            {
                switch (status)
                {
                case VIPRequestStatus::Pending:
                    return "Pending";
                case VIPRequestStatus::Approved:
                    return "Approved";
                case VIPRequestStatus::Cancelled:
                    return "Cancelled";
                case VIPRequestStatus::Rejected:
                    return "Rejected";
                }
                return "Pending";
            }

            bool ValidDate(const std::string &date)
            {
                return date.empty() || management::IsValidDate(date);
            }

            bool HasCustomer(const CustomerList &customers, const std::string &id)
            {
                bool found = false;
                customers.traverse([&](const data::Customer &customer)
                {
                    if (customer.ID == id)
                        found = true;
                });
                return found;
            }

            bool HasCustomerIdentity(const CustomerList &customers, const std::string &identityNumber)
            {
                bool found = false;
                customers.traverse([&](const data::Customer &customer)
                {
                    if (customer.IdentityNumber == identityNumber)
                        found = true;
                });
                return found;
            }

            bool HasRoom(const RoomList &rooms, const data::RoomKey &key)
            {
                data::Room probe;
                probe.Floor = key.Floor;
                probe.RoomNumber = key.RoomNumber;
                return rooms.find(probe) != nullptr;
            }

            const data::Room *FindRoom(const RoomList &rooms, const data::RoomKey &key)
            {
                data::Room probe;
                probe.Floor = key.Floor;
                probe.RoomNumber = key.RoomNumber;
                return rooms.find(probe);
            }

            const data::Booking *FindBooking(const BookingList &bookings, const std::string &id)
            {
                data::Booking probe;
                probe.ID = id;
                return bookings.find(probe);
            }

            const data::Stay *FindStay(const StayList &stays, const std::string &id)
            {
                const data::Stay *result = nullptr;
                stays.traverse([&](const data::Stay &stay)
                {
                    if (stay.ID == id)
                        result = &stay;
                });
                return result;
            }

            bool HasInvoice(const InvoiceList &invoices, const std::string &id)
            {
                bool found = false;
                invoices.traverse([&](const data::Invoice &invoice)
                {
                    if (invoice.ID == id)
                        found = true;
                });
                return found;
            }

            bool HasPayment(const PaymentList &payments, const std::string &id)
            {
                bool found = false;
                payments.traverse([&](const data::Payment &payment)
                {
                    if (payment.ID == id)
                        found = true;
                });
                return found;
            }

            const data::Payment *FindPayment(const PaymentList &payments, const std::string &id)
            {
                const data::Payment *result = nullptr;
                payments.traverse([&](const data::Payment &payment)
                {
                    if (payment.ID == id)
                        result = &payment;
                });
                return result;
            }

            bool HasVIPRequest(const VIPBookingRequestList &requests, const std::string &id)
            {
                bool found = false;
                requests.traverse([&](const data::VIPBookingRequest &request)
                {
                    if (request.ID == id)
                        found = true;
                });
                return found;
            }
        }

        bool Storage::Load(data::SharedData &sharedData, std::string &error)
        {
            error.clear();

            CustomerList customers;
            RoomTypeList roomTypes;
            RoomList rooms;
            BookingList bookings;
            StayList stays;
            InvoiceList invoices;
            PaymentList payments;
            VIPBookingRequestList vipRequests;

            if (!LoadCustomers(customers, error) ||
                !LoadRoomTypes(roomTypes, error) ||
                !LoadRooms(rooms, error) ||
                !LoadBookings(bookings, error) ||
                !LoadStays(stays, error) ||
                !LoadInvoices(invoices, error) ||
                !LoadPayments(payments, error) ||
                !LoadVIPBookingRequests(vipRequests, error))
                return false;

            bool relationshipsValid = true;
            rooms.inorder([&](const data::Room &room)
            {
                bool validType = false;
                roomTypes.traverse([&](const data::RoomType &type)
                {
                    if (type.ID == room.RoomTypeID)
                        validType = true;
                });
                if (!validType)
                {
                    error = "Phong " + std::to_string(room.Floor) + "-" +
                            std::to_string(room.RoomNumber) + " tham chieu loai phong khong ton tai.";
                    relationshipsValid = false;
                }
            });
            bookings.inorder([&](const data::Booking &booking)
            {
                const data::Room *room = FindRoom(rooms, booking.Room);
                if (!HasCustomer(customers, booking.CustomerID) || !room ||
                    ((booking.Status == BookingStatus::Pending ||
                      booking.Status == BookingStatus::Confirmed) &&
                     booking.CheckOutDate >= management::Today() &&
                     booking.NumberOfGuests > room->Capacity))
                {
                    error = "Booking " + booking.ID +
                            " tham chieu khong hop le hoac vuot suc chua phong.";
                    relationshipsValid = false;
                }
            });
            stays.traverse([&](const data::Stay &stay)
            {
                const data::Booking *booking = FindBooking(bookings, stay.BookingID);
                if (!booking || !HasCustomer(customers, stay.CustomerID) ||
                    !HasRoom(rooms, stay.Room) ||
                    (booking && (booking->CustomerID != stay.CustomerID || !(booking->Room == stay.Room))))
                {
                    error = "Stay " + stay.ID +
                            " tham chieu booking, khach hang hoac phong khong hop le.";
                    relationshipsValid = false;
                }
                stay.GuestIDs.traverse([&](const std::string &guestID)
                {
                    if (!HasCustomer(customers, guestID))
                    {
                        error = "Stay " + stay.ID + " tham chieu khach luu tru khong ton tai: " + guestID;
                        relationshipsValid = false;
                    }
                });
            });
            invoices.traverse([&](const data::Invoice &invoice)
            {
                const data::Stay *stay = FindStay(stays, invoice.StayID);
                if (!stay || !HasCustomer(customers, invoice.CustomerID) ||
                    (stay && stay->CustomerID != invoice.CustomerID))
                {
                    error = "Invoice " + invoice.ID +
                            " tham chieu stay hoac khach hang khong hop le.";
                    relationshipsValid = false;
                }

                double netPaid = 0.0;
                payments.traverse([&](const data::Payment &payment)
                {
                    if (payment.InvoiceID == invoice.ID)
                        netPaid += payment.Type == PaymentType::Charge ? payment.Amount : -payment.Amount;
                });
                if (netPaid > invoice.TotalAmount + 0.005)
                {
                    error = "Thanh toan cho invoice " + invoice.ID + " vuot tong hoa don.";
                    relationshipsValid = false;
                }
            });
            payments.traverse([&](const data::Payment &payment)
            {
                if (!HasInvoice(invoices, payment.InvoiceID))
                {
                    error = "Payment " + payment.ID + " tham chieu invoice khong ton tai.";
                    relationshipsValid = false;
                }
                if (payment.Type == PaymentType::Charge)
                {
                    if (!payment.RelatedPaymentID.empty())
                    {
                        error = "Payment thu tien " + payment.ID + " khong duoc tham chieu giao dich goc.";
                        relationshipsValid = false;
                    }
                    return;
                }

                const data::Payment *original = FindPayment(payments, payment.RelatedPaymentID);
                if (!original || original->Type != PaymentType::Charge ||
                    original->InvoiceID != payment.InvoiceID)
                {
                    error = "Refund " + payment.ID + " tham chieu giao dich thu tien khong hop le.";
                    relationshipsValid = false;
                    return;
                }
                double refunded = 0.0;
                payments.traverse([&](const data::Payment &candidate)
                {
                    if (candidate.Type == PaymentType::Refund &&
                        candidate.RelatedPaymentID == original->ID)
                        refunded += candidate.Amount;
                });
                if (refunded > original->Amount + 0.005)
                {
                    error = "Tong hoan tien vuot giao dich goc " + original->ID + ".";
                    relationshipsValid = false;
                }
            });
            vipRequests.traverse([&](const data::VIPBookingRequest &request)
            {
                if (!HasCustomer(customers, request.CustomerID) ||
                    ((request.Room.Floor != 0 || request.Room.RoomNumber != 0) && !HasRoom(rooms, request.Room)))
                {
                    error = "VIP request " + request.ID + " tham chieu khach hang hoac phong khong ton tai.";
                    relationshipsValid = false;
                }
            });
            if (!relationshipsValid)
                return false;

            sharedData.customers = std::move(customers);
            sharedData.roomTypes = std::move(roomTypes);
            sharedData.rooms = std::move(rooms);
            sharedData.bookings = std::move(bookings);
            sharedData.stays = std::move(stays);
            sharedData.invoices = std::move(invoices);
            sharedData.payments = std::move(payments);
            sharedData.vipBookingRequests = std::move(vipRequests);
            return true;
        }

        bool Storage::Save(const data::SharedData &sharedData, std::string &error)
        {
            error.clear();
            return SaveCustomers(sharedData.customers, error) &&
                   SaveRoomTypes(sharedData.roomTypes, error) &&
                   SaveRooms(sharedData.rooms, error) &&
                   SaveBookings(sharedData.bookings, error) &&
                   SaveStays(sharedData.stays, error) &&
                   SaveInvoices(sharedData.invoices, error) &&
                   SavePayments(sharedData.payments, error) &&
                   SaveVIPBookingRequests(sharedData.vipBookingRequests, error);
        }

        bool LoadCustomers(CustomerList &customers, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("customers.txt", file, error))
                return false;
            CustomerList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Customer customer;
                if (!(record >> std::quoted(customer.ID) >> std::quoted(customer.FullName) >>
                      std::quoted(customer.PhoneNumber) >> std::quoted(customer.Email) >>
                      std::quoted(customer.Address) >> std::quoted(customer.IdentityNumber)) ||
                    customer.ID.empty() || !ReadOptionalActive(record, customer.Active))
                {
                    error = "Du lieu khach hang khong hop le tai customers.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                if (HasCustomer(loaded, customer.ID) ||
                    HasCustomerIdentity(loaded, customer.IdentityNumber))
                {
                    error = "Ma hoac so dinh danh khach hang bi trung tai customers.txt dong " +
                            std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(customer));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file customers.txt.";
                return false;
            }
            customers = std::move(loaded);
            return true;
        }

        bool LoadRooms(RoomList &rooms, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("rooms.txt", file, error))
                return false;
            RoomList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Room room;
                std::string status;
                if (!(record >> room.Floor >> room.RoomNumber >> std::quoted(room.RoomTypeID) >>
                      room.Capacity >> room.PricePerNight >> status >> std::quoted(room.Description)) ||
                    room.Floor < 0 || room.RoomNumber < 1 || room.Capacity < 1 ||
                    !std::isfinite(room.PricePerNight) || room.PricePerNight < 0 ||
                    !ParseRoomStatus(status, room.Status) || !ReadOptionalActive(record, room.Active))
                {
                    error = "Du lieu phong khong hop le tai rooms.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                if (loaded.find(room))
                {
                    error = "Dinh danh phong bi trung tai rooms.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.insert(std::move(room));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file rooms.txt.";
                return false;
            }
            rooms = std::move(loaded);
            return true;
        }

        bool LoadRoomTypes(RoomTypeList &roomTypes, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("room_types.txt", file, error))
                return false;
            RoomTypeList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::RoomType roomType;
                if (!(record >> std::quoted(roomType.ID) >> std::quoted(roomType.Name) >>
                      roomType.Capacity >> roomType.BasePrice >> std::quoted(roomType.Description)) ||
                    roomType.ID.empty() || roomType.Capacity < 1 ||
                    !std::isfinite(roomType.BasePrice) || roomType.BasePrice < 0 ||
                    !ReadOptionalActive(record, roomType.Active))
                {
                    error = "Du lieu loai phong khong hop le tai room_types.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                bool duplicate = false;
                loaded.traverse([&](const data::RoomType &existing)
                {
                    if (existing.ID == roomType.ID)
                        duplicate = true;
                });
                if (duplicate)
                {
                    error = "Ma loai phong bi trung tai room_types.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(roomType));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file room_types.txt.";
                return false;
            }
            roomTypes = std::move(loaded);
            return true;
        }

        bool LoadBookings(BookingList &bookings, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("bookings.txt", file, error))
                return false;
            BookingList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Booking booking;
                std::string status;
                if (!(record >> std::quoted(booking.ID) >> std::quoted(booking.CustomerID) >>
                      booking.Room.Floor >> booking.Room.RoomNumber >>
                      std::quoted(booking.BookingDate) >> std::quoted(booking.CheckInDate) >>
                      std::quoted(booking.CheckOutDate) >> booking.NumberOfGuests >>
                      booking.PricePerNight >> booking.TotalPrice >> booking.DepositPaid >>
                      status >> std::quoted(booking.CancellationReason)) ||
                    !FinishRecord(record) || booking.ID.empty() || booking.CustomerID.empty() ||
                    booking.Room.Floor < 0 || booking.Room.RoomNumber < 1 ||
                    !management::IsValidDate(booking.BookingDate) ||
                    !management::IsValidDate(booking.CheckInDate) ||
                    !management::IsValidDate(booking.CheckOutDate) ||
                    booking.CheckOutDate <= booking.CheckInDate || booking.NumberOfGuests < 1 ||
                    !std::isfinite(booking.PricePerNight) || !std::isfinite(booking.TotalPrice) ||
                    !std::isfinite(booking.DepositPaid) || booking.PricePerNight < 0 ||
                    booking.TotalPrice < 0 || booking.DepositPaid < 0 ||
                    booking.DepositPaid > booking.TotalPrice || !ParseBookingStatus(status, booking.Status))
                {
                    error = "Du lieu dat phong khong hop le tai bookings.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                if (loaded.find(booking))
                {
                    error = "Ma booking bi trung tai bookings.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.insert(std::move(booking));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file bookings.txt.";
                return false;
            }
            bookings = std::move(loaded);
            return true;
        }

        bool LoadStays(StayList &stays, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("stays.txt", file, error))
                return false;
            StayList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Stay stay;
                std::string status;
                std::size_t guestCount = 0;
                if (!(record >> std::quoted(stay.ID) >> std::quoted(stay.BookingID) >>
                      std::quoted(stay.CustomerID) >> stay.Room.Floor >> stay.Room.RoomNumber >>
                      std::quoted(stay.ActualCheckIn) >> std::quoted(stay.ActualCheckOut) >>
                      status >> guestCount) ||
                    stay.ID.empty() || stay.BookingID.empty() || stay.CustomerID.empty() ||
                    stay.Room.Floor < 0 || stay.Room.RoomNumber < 1 ||
                    !management::IsValidDate(stay.ActualCheckIn) ||
                    !ValidDate(stay.ActualCheckOut) ||
                    (!stay.ActualCheckOut.empty() && stay.ActualCheckOut < stay.ActualCheckIn) ||
                    !ParseStayStatus(status, stay.Status) || guestCount == 0 || guestCount > 1000 ||
                    (stay.Status == StayStatus::Active && !stay.ActualCheckOut.empty()) ||
                    (stay.Status == StayStatus::Completed && stay.ActualCheckOut.empty()))
                {
                    error = "Du lieu stay khong hop le tai stays.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                bool guestParseFailed = false;
                for (std::size_t guestIndex = 0; guestIndex < guestCount; ++guestIndex)
                {
                    std::string guestID;
                    if (!(record >> std::quoted(guestID)) || guestID.empty())
                    {
                        guestParseFailed = true;
                        break;
                    }
                    bool duplicateGuest = false;
                    stay.GuestIDs.traverse([&](const std::string &existingID)
                    {
                        if (existingID == guestID)
                            duplicateGuest = true;
                    });
                    if (duplicateGuest)
                    {
                        guestParseFailed = true;
                        break;
                    }
                    stay.GuestIDs.pushBack(std::move(guestID));
                }
                if (guestParseFailed || !FinishRecord(record))
                {
                    error = "Danh sach khach cua stay khong hop le tai stays.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                bool duplicate = false;
                loaded.traverse([&](const data::Stay &existing)
                {
                    if (existing.ID == stay.ID)
                        duplicate = true;
                });
                if (duplicate)
                {
                    error = "Ma stay bi trung tai stays.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(stay));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file stays.txt.";
                return false;
            }
            stays = std::move(loaded);
            return true;
        }

        bool LoadInvoices(InvoiceList &invoices, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("invoices.txt", file, error))
                return false;
            InvoiceList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Invoice invoice;
                std::string status;
                if (!(record >> std::quoted(invoice.ID) >> std::quoted(invoice.StayID) >>
                      std::quoted(invoice.CustomerID) >> std::quoted(invoice.IssueDate) >>
                      std::quoted(invoice.DueDate) >> invoice.RoomCharge >> invoice.ServiceCharge >>
                      invoice.Discount >> invoice.Tax >> invoice.TotalAmount >> status) ||
                    !FinishRecord(record) || invoice.ID.empty() || invoice.StayID.empty() ||
                    invoice.CustomerID.empty() || !management::IsValidDate(invoice.IssueDate) ||
                    !management::IsValidDate(invoice.DueDate) || invoice.DueDate < invoice.IssueDate ||
                    !std::isfinite(invoice.RoomCharge) || !std::isfinite(invoice.ServiceCharge) ||
                    !std::isfinite(invoice.Discount) || !std::isfinite(invoice.Tax) ||
                    !std::isfinite(invoice.TotalAmount) || invoice.RoomCharge < 0 ||
                    invoice.ServiceCharge < 0 || invoice.Discount < 0 || invoice.Tax < 0 ||
                    invoice.TotalAmount < 0 ||
                    !ParseInvoiceStatus(status, invoice.Status))
                {
                    error = "Du lieu invoice khong hop le tai invoices.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                const double calculated = invoice.RoomCharge + invoice.ServiceCharge +
                                          invoice.Tax - invoice.Discount;
                if (std::fabs(calculated - invoice.TotalAmount) > 0.01)
                {
                    error = "Tong invoice khong khop cac khoan muc tai invoices.txt dong " +
                            std::to_string(lineNumber);
                    return false;
                }
                if (HasInvoice(loaded, invoice.ID))
                {
                    error = "Ma invoice bi trung tai invoices.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(invoice));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file invoices.txt.";
                return false;
            }
            invoices = std::move(loaded);
            return true;
        }

        bool LoadPayments(PaymentList &payments, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("payments.txt", file, error))
                return false;
            PaymentList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::Payment payment;
                std::string type;
                if (!(record >> std::quoted(payment.ID) >> std::quoted(payment.InvoiceID) >>
                      payment.Amount >> std::quoted(payment.PaymentDate) >>
                      std::quoted(payment.PaymentMethod) >> std::quoted(payment.TransactionReference) >>
                      type >> std::quoted(payment.RelatedPaymentID) >> std::quoted(payment.Reason)) ||
                    !FinishRecord(record) || payment.ID.empty() || payment.InvoiceID.empty() ||
                    !std::isfinite(payment.Amount) || payment.Amount <= 0 ||
                    !management::IsValidDate(payment.PaymentDate) ||
                    !ParsePaymentType(type, payment.Type))
                {
                    error = "Du lieu payment khong hop le tai payments.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                if (HasPayment(loaded, payment.ID))
                {
                    error = "Ma payment bi trung tai payments.txt dong " + std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(payment));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file payments.txt.";
                return false;
            }
            payments = std::move(loaded);
            return true;
        }

        bool LoadVIPBookingRequests(VIPBookingRequestList &requests, std::string &error)
        {
            std::ifstream file;
            if (!OpenInput("vip_booking_requests.txt", file, error))
                return false;
            VIPBookingRequestList loaded;
            std::string line;
            std::size_t lineNumber = 0;
            while (std::getline(file, line))
            {
                ++lineNumber;
                if (line.empty() || line[0] == '#')
                    continue;
                std::istringstream record(line);
                data::VIPBookingRequest request;
                std::string status;
                if (!(record >> std::quoted(request.ID) >> std::quoted(request.CustomerID) >>
                      request.Room.Floor >> request.Room.RoomNumber >>
                      std::quoted(request.RequestDate) >> std::quoted(request.CheckInDate) >>
                      std::quoted(request.CheckOutDate) >> request.NumberOfGuests >> request.Priority >>
                      std::quoted(request.SpecialRequirements) >> status >>
                      std::quoted(request.ApprovedBy) >> std::quoted(request.ProcessingNote)) ||
                    !FinishRecord(record) || request.ID.empty() || request.CustomerID.empty() ||
                    request.Room.Floor < 0 || request.Room.RoomNumber < 0 ||
                    ((request.Room.Floor == 0) != (request.Room.RoomNumber == 0)) ||
                    !management::IsValidDate(request.RequestDate) ||
                    !management::IsValidDate(request.CheckInDate) ||
                    !management::IsValidDate(request.CheckOutDate) ||
                    request.CheckOutDate <= request.CheckInDate || request.NumberOfGuests < 1 ||
                    request.Priority < 1 || request.Priority > 5 || !ParseVIPStatus(status, request.Status))
                {
                    error = "Du lieu VIP request khong hop le tai vip_booking_requests.txt dong " +
                            std::to_string(lineNumber);
                    return false;
                }
                if (HasVIPRequest(loaded, request.ID))
                {
                    error = "Ma VIP request bi trung tai vip_booking_requests.txt dong " +
                            std::to_string(lineNumber);
                    return false;
                }
                loaded.pushBack(std::move(request));
            }
            if (!file.eof())
            {
                error = "Loi khi doc file vip_booking_requests.txt.";
                return false;
            }
            requests = std::move(loaded);
            return true;
        }

        bool SaveCustomers(const CustomerList &customers, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("customers.txt", file, error))
                return false;
            customers.traverse([&](const data::Customer &customer)
            {
                file << std::quoted(customer.ID) << ' ' << std::quoted(customer.FullName) << ' '
                     << std::quoted(customer.PhoneNumber) << ' ' << std::quoted(customer.Email) << ' '
                     << std::quoted(customer.Address) << ' ' << std::quoted(customer.IdentityNumber) << ' '
                     << (customer.Active ? 1 : 0) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file customers.txt.";
                return false;
            }
            return true;
        }

        bool SaveRooms(const RoomList &rooms, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("rooms.txt", file, error))
                return false;
            file << std::setprecision(17);
            rooms.inorder([&](const data::Room &room)
            {
                file << room.Floor << ' ' << room.RoomNumber << ' ' << std::quoted(room.RoomTypeID) << ' '
                     << room.Capacity << ' ' << room.PricePerNight << ' ' << RoomStatusName(room.Status) << ' '
                     << std::quoted(room.Description) << ' ' << (room.Active ? 1 : 0) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file rooms.txt.";
                return false;
            }
            return true;
        }

        bool SaveRoomTypes(const RoomTypeList &roomTypes, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("room_types.txt", file, error))
                return false;
            file << std::setprecision(17);
            roomTypes.traverse([&](const data::RoomType &roomType)
            {
                file << std::quoted(roomType.ID) << ' ' << std::quoted(roomType.Name) << ' '
                     << roomType.Capacity << ' ' << roomType.BasePrice << ' '
                     << std::quoted(roomType.Description) << ' ' << (roomType.Active ? 1 : 0) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file room_types.txt.";
                return false;
            }
            return true;
        }

        bool SaveBookings(const BookingList &bookings, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("bookings.txt", file, error))
                return false;
            file << std::setprecision(17);
            bookings.inorder([&](const data::Booking &booking)
            {
                file << std::quoted(booking.ID) << ' ' << std::quoted(booking.CustomerID) << ' '
                     << booking.Room.Floor << ' ' << booking.Room.RoomNumber << ' '
                     << std::quoted(booking.BookingDate) << ' ' << std::quoted(booking.CheckInDate) << ' '
                     << std::quoted(booking.CheckOutDate) << ' ' << booking.NumberOfGuests << ' '
                     << booking.PricePerNight << ' ' << booking.TotalPrice << ' ' << booking.DepositPaid << ' '
                     << BookingStatusName(booking.Status) << ' '
                     << std::quoted(booking.CancellationReason) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file bookings.txt.";
                return false;
            }
            return true;
        }

        bool SaveStays(const StayList &stays, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("stays.txt", file, error))
                return false;
            stays.traverse([&](const data::Stay &stay)
            {
                file << std::quoted(stay.ID) << ' ' << std::quoted(stay.BookingID) << ' '
                     << std::quoted(stay.CustomerID) << ' ' << stay.Room.Floor << ' '
                     << stay.Room.RoomNumber << ' ' << std::quoted(stay.ActualCheckIn) << ' '
                     << std::quoted(stay.ActualCheckOut) << ' ' << StayStatusName(stay.Status) << ' '
                     << stay.GuestIDs.size();
                stay.GuestIDs.traverse([&](const std::string &guestID)
                {
                    file << ' ' << std::quoted(guestID);
                });
                file << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file stays.txt.";
                return false;
            }
            return true;
        }

        bool SaveInvoices(const InvoiceList &invoices, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("invoices.txt", file, error))
                return false;
            file << std::setprecision(17);
            invoices.traverse([&](const data::Invoice &invoice)
            {
                file << std::quoted(invoice.ID) << ' ' << std::quoted(invoice.StayID) << ' '
                     << std::quoted(invoice.CustomerID) << ' ' << std::quoted(invoice.IssueDate) << ' '
                     << std::quoted(invoice.DueDate) << ' ' << invoice.RoomCharge << ' '
                     << invoice.ServiceCharge << ' ' << invoice.Discount << ' ' << invoice.Tax << ' '
                     << invoice.TotalAmount << ' ' << InvoiceStatusName(invoice.Status) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file invoices.txt.";
                return false;
            }
            return true;
        }

        bool SavePayments(const PaymentList &payments, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("payments.txt", file, error))
                return false;
            file << std::setprecision(17);
            payments.traverse([&](const data::Payment &payment)
            {
                file << std::quoted(payment.ID) << ' ' << std::quoted(payment.InvoiceID) << ' '
                     << payment.Amount << ' ' << std::quoted(payment.PaymentDate) << ' '
                     << std::quoted(payment.PaymentMethod) << ' '
                     << std::quoted(payment.TransactionReference) << ' '
                     << PaymentTypeName(payment.Type) << ' '
                     << std::quoted(payment.RelatedPaymentID) << ' '
                     << std::quoted(payment.Reason) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file payments.txt.";
                return false;
            }
            return true;
        }

        bool SaveVIPBookingRequests(const VIPBookingRequestList &requests, std::string &error)
        {
            std::ofstream file;
            if (!OpenOutput("vip_booking_requests.txt", file, error))
                return false;
            requests.traverse([&](const data::VIPBookingRequest &request)
            {
                file << std::quoted(request.ID) << ' ' << std::quoted(request.CustomerID) << ' '
                     << request.Room.Floor << ' ' << request.Room.RoomNumber << ' '
                     << std::quoted(request.RequestDate) << ' ' << std::quoted(request.CheckInDate) << ' '
                     << std::quoted(request.CheckOutDate) << ' ' << request.NumberOfGuests << ' '
                     << request.Priority << ' ' << std::quoted(request.SpecialRequirements) << ' '
                     << VIPStatusName(request.Status) << ' ' << std::quoted(request.ApprovedBy) << ' '
                     << std::quoted(request.ProcessingNote) << '\n';
            });
            if (!file)
            {
                error = "Loi khi ghi file vip_booking_requests.txt.";
                return false;
            }
            return true;
        }
    }
}
