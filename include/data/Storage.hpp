#pragma once

#include "SharedData.hpp"

#include <string>

namespace hotel
{
    using namespace data;
    namespace storage
    {
        class Storage
        {
        public:
            bool Load(
                data::SharedData &sharedData,
                std::string &error);

            bool Save(
                const data::SharedData &sharedData,
                std::string &error);
        };
        
        bool LoadCustomers(CustomerList &customers, std::string &error);
        bool LoadRooms(RoomList &rooms, std::string &error);
        bool LoadRoomTypes(RoomTypeList &roomTypes, std::string &error);
        bool LoadBookings(BookingList &bookings, std::string &error);
        bool LoadStays(StayList &stays, std::string &error);
        bool LoadInvoices(InvoiceList &invoices, std::string &error);
        bool LoadPayments(PaymentList &payments, std::string &error);
        bool LoadVIPBookingRequests(VIPBookingRequestList &requests, std::string &error);

        bool SaveCustomers(const CustomerList &customers, std::string &error);
        bool SaveRooms(const RoomList &rooms, std::string &error);
        bool SaveRoomTypes(const RoomTypeList &roomTypes, std::string &error);
        bool SaveBookings(const BookingList &bookings, std::string &error);
        bool SaveStays(const StayList &stays, std::string &error);
        bool SaveInvoices(const InvoiceList &invoices, std::string &error);
        bool SavePayments(const PaymentList &payments, std::string &error);
        bool SaveVIPBookingRequests(const VIPBookingRequestList &requests, std::string &error);
    }

}