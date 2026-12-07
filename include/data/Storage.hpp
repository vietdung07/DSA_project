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
        
        bool LoadCustomers(CustomerList &Customers, std::string& error);
        bool LoadRooms(RoomList &Rooms, std::string& error);
        bool LoadRoomTypes(RoomTypeList &RoomTypes, std::string& error);
        bool LoadBookings(BookingList &Bookings, std::string& error);
        bool LoadStay(StayList &Stay, std::string& error);
        // bool LoadService(vector<Customer>& customers);
        // bool LoadServiceUsage(vector<Customer>& customers);
        bool LoadInvoices(InvoiceList &Invoices, std::string& error);
        // bool LoadCleaningRequests(CleaningRequestList &CleaningRequests, std::string& error);
        // bool LoadMaintenanceRequests(MaintenanceRequestList &MaintenanceRequests, std::string& error);
        bool LoadVIPBookingRequests(VIPBookingRequestList &VIPBookingRequests, std::string& error);

        bool SaveCustomers(const CustomerList &Customers, std::string& error);
        bool SaveRooms(const RoomList &Rooms, std::string& error);
        bool SaveRoomTypes(const RoomTypeList &RoomTypes, std::string& error);
        bool SaveBookings(const BookingList &Bookings, std::string& error);
        bool SaveStay(const StayList &Stay, std::string& error);
        // bool LoadService(vector<Customer>& customers);
        // bool LoadServiceUsage(vector<Customer>& customers);
        bool SaveInvoices(const InvoiceList &Invoices, std::string& error);
        // bool SaveCleaningRequests(const CleaningRequestList &CleaningRequests, std::string& error);
        // bool SaveMaintenanceRequests(const MaintenanceRequestList &MaintenanceRequests, std::string& error);
        bool SaveVIPBookingRequests(const VIPBookingRequestList &VIPBookingRequests, std::string& error);
    }

}