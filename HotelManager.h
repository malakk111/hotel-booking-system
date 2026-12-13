#pragma once
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "Booking.h"
#include "Date.h"
#include "Money.h"
#include "Observer.h"
#include "RoomFactory.h"
#include "Strategies.h"

// Singleton pattern
class HotelManager {
public:
    static HotelManager& getInstance() {
        static HotelManager instance;
        return instance;
    }
    HotelManager(const HotelManager&)            = delete;
    HotelManager& operator=(const HotelManager&) = delete;

    bool addRoom(const std::string& type, int number, const std::string& view) {
        auto it = factories_.find(type);
        if (it == factories_.end() || findRoom(number)) return false;
        rooms_.push_back(it->second->createRoom(number, view));
        return true;
    }

    void addDefaultRooms() {
        addRoom("Single", 101, "City view");
        addRoom("Single", 102, "Garden view");
        addRoom("Single", 103, "Pool view");
        addRoom("Double", 201, "Garden view");
        addRoom("Double", 202, "Nile view");
        addRoom("Double", 203, "Pool view");
        addRoom("Suite",  301, "Nile view");
        addRoom("Suite",  302, "Panoramic Nile view from the top floor");
    }

    Room* findRoom(int number) const {
        for (const auto& r : rooms_)
            if (r->getNumber() == number) return r.get();
        return nullptr;
    }

    const std::vector<std::unique_ptr<Room>>& getRooms() const { return rooms_; }

    const Booking* findConflict(int roomNumber, const Date& checkIn, const Date& checkOut) const {
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->isActive() && b->overlaps(checkIn, checkOut))
                return b.get();
        return nullptr;
    }

    bool isRoomAvailable(int roomNumber, const Date& checkIn, const Date& checkOut) const {
        return findRoom(roomNumber) && !findConflict(roomNumber, checkIn, checkOut);
    }

    int countAvailableRooms(const Date& checkIn, const Date& checkOut) const {
        int n = 0;
        for (const auto& r : rooms_)
            if (!findConflict(r->getNumber(), checkIn, checkOut)) ++n;
        return n;
    }

    bool isOccupied(int roomNumber) const {
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->getStatus() == BookingStatus::CheckedIn)
                return true;
        return false;
    }

    void listRooms() const {
        std::cout << "\n" << std::left << std::setw(8) << "Room" << std::setw(10) << "Type"
                  << std::setw(10) << "Guests" << std::setw(16) << "Price/night" << "Right now\n"
                  << "------------------------------------------------------\n";
        for (const auto& r : rooms_) {
            std::cout << std::left << std::setw(8) << r->getNumber() << std::setw(10) << r->getType()
                      << std::setw(10) << r->getCapacity()
                      << std::setw(16) << (money(r->getPricePerNight()) + " EGP")
                      << (isOccupied(r->getNumber()) ? "Occupied" : "Vacant") << "\n"
                      << "        " << r->getDescription() << "\n";
        }
    }

    int countOccupied() const {
        int n = 0;
        for (const auto& b : bookings_) if (b->getStatus() == BookingStatus::CheckedIn) ++n;
        return n;
    }

    int countActiveBookings() const {
        int n = 0;
        for (const auto& b : bookings_) if (b->isActive()) ++n;
        return n;
    }

    int countArrivals(const Date& day) const {
        int n = 0;
        for (const auto& b : bookings_)
            if (b->getCheckIn() == day &&
                (b->getStatus() == BookingStatus::Confirmed || b->getStatus() == BookingStatus::Pending)) ++n;
        return n;
    }

    double totalRevenue() const {
        double sum = 0;
        for (const auto& b : bookings_) {
            BookingStatus s = b->getStatus();
            if (s == BookingStatus::Confirmed || s == BookingStatus::CheckedIn || s == BookingStatus::CheckedOut)
                sum += b->getTotal();
        }
        return sum;
    }

    const Booking* nextBooking(int roomNumber, const Date& from) const {
        const Booking* best = nullptr;
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->isActive() && b->getCheckOut() > from &&
                (!best || b->getCheckIn() < best->getCheckIn()))
                best = b.get();
        return best;
    }

    void listRoomsForDates(const Date& checkIn, const Date& checkOut) const {
        std::cout << "\nRooms from " << checkIn.toString() << " to " << checkOut.toString()
                  << " (" << nightsBetween(checkIn, checkOut) << " night(s)):\n"
                  << std::left << std::setw(8) << "Room" << std::setw(10) << "Type"
                  << std::setw(10) << "Guests" << std::setw(16) << "Price/night" << "Status\n"
                  << "----------------------------------------------------------------------\n";
        for (const auto& r : rooms_) {
            const Booking* c = findConflict(r->getNumber(), checkIn, checkOut);
            std::cout << std::left << std::setw(8) << r->getNumber() << std::setw(10) << r->getType()
                      << std::setw(10) << r->getCapacity()
                      << std::setw(16) << (money(r->getPricePerNight()) + " EGP");
            if (c) std::cout << "Booked (" << c->getCheckIn().toString() << " to "
                             << c->getCheckOut().toString() << ")\n";
            else   std::cout << "Available\n";
        }
    }

    Booking* createBooking(const std::string& guest, const std::string& phone, Room& room,
                           const Date& checkIn, const Date& checkOut, const std::vector<int>& services,
                           std::shared_ptr<PricingStrategy> pricing) {
        if (nightsBetween(checkIn, checkOut) < 1) return nullptr;
        if (findConflict(room.getNumber(), checkIn, checkOut)) return nullptr;
        auto booking = std::make_unique<Booking>(nextId_++, guest, phone, room, checkIn, checkOut,
                                                 services, std::move(pricing));
        for (const auto& o : observers_) booking->attach(o);
        bookings_.push_back(std::move(booking));
        save();
        return bookings_.back().get();
    }

    static std::string normalizePhone(const std::string& text) {
        std::string digits;
        for (char c : text)
            if (std::isdigit(static_cast<unsigned char>(c))) digits += c;
        if (digits.size() == 12 && digits.compare(0, 2, "20") == 0) digits = digits.substr(1);
        return digits;
    }

    static bool isValidPhone(const std::string& phone) {
        return phone.size() == 11 && phone[0] == '0' && phone[1] == '1' &&
               std::string("0125").find(phone[2]) != std::string::npos;
    }

    // Earlier bookings of this mobile number (cancelled ones do not count)
    std::vector<const Booking*> bookingsForPhone(const std::string& phone) const {
        std::vector<const Booking*> result;
        for (const auto& b : bookings_)
            if (b->getPhone() == phone && b->getStatus() != BookingStatus::Cancelled) result.push_back(b.get());
        return result;
    }

    bool isReturningCustomer(const std::string& phone) const { return !bookingsForPhone(phone).empty(); }

    std::vector<const Booking*> search(const std::string& query) const {
        std::string text = lower(query), digits = normalizePhone(query);
        std::vector<const Booking*> result;
        for (const auto& b : bookings_) {
            bool byPhone = !digits.empty() && b->getPhone().find(digits) != std::string::npos;
            bool byName  = !text.empty() && lower(b->getGuest()).find(text) != std::string::npos;
            if (byPhone || byName) result.push_back(b.get());
        }
        return result;
    }

    int useStorage(const std::string& path) {
        storagePath_ = path;
        return load();
    }

    Booking* findBooking(int id) const {
        for (const auto& b : bookings_)
            if (b->getId() == id) return b.get();
        return nullptr;
    }

    const std::vector<std::unique_ptr<Booking>>& getBookings() const { return bookings_; }

    bool confirmBooking(int id, const PaymentStrategy& payment) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::Pending) return false;
        std::cout << "Paying with " << payment.getName() << "...\n";
        payment.pay(b->getTotal());
        b->setStatus(BookingStatus::Confirmed);
        save();
        return true;
    }

    bool checkIn(int id) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::Confirmed) return false;
        b->setStatus(BookingStatus::CheckedIn);
        save();
        return true;
    }

    bool checkOut(int id) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::CheckedIn) return false;
        b->setStatus(BookingStatus::CheckedOut);
        save();
        return true;
    }

    bool cancelBooking(int id) {
        Booking* b = findBooking(id);
        if (!b) return false;
        BookingStatus s = b->getStatus();
        if (s != BookingStatus::Pending && s != BookingStatus::Confirmed) return false;
        b->setStatus(BookingStatus::Cancelled);
        save();
        return true;
    }

    void listBookings() const {
        std::vector<const Booking*> all;
        for (const auto& b : bookings_) all.push_back(b.get());
        printBookings(all);
    }

    void printBookings(const std::vector<const Booking*>& list) const {
        if (list.empty()) { std::cout << "\nNo bookings found.\n"; return; }
        std::cout << "\n" << std::left << std::setw(5) << "ID" << std::setw(16) << "Guest"
                  << std::setw(14) << "Mobile" << std::setw(7) << "Room" << std::setw(13) << "Check-in"
                  << std::setw(13) << "Check-out" << std::setw(13) << "Total (EGP)" << "Status\n"
                  << "----------------------------------------------------------------------------------------\n";
        for (const Booking* b : list) {
            std::cout << std::left << std::setw(5) << b->getId() << std::setw(16) << b->getGuest()
                      << std::setw(14) << b->getPhone()
                      << std::setw(7) << b->getRoom().getNumber()
                      << std::setw(13) << b->getCheckIn().toString()
                      << std::setw(13) << b->getCheckOut().toString()
                      << std::setw(13) << money(b->getTotal())
                      << toString(b->getStatus()) << "\n";
        }
    }

private:
    HotelManager() {
        factories_["Single"] = std::make_unique<SingleRoomFactory>();
        factories_["Double"] = std::make_unique<DoubleRoomFactory>();
        factories_["Suite"]  = std::make_unique<SuiteRoomFactory>();

        observers_.push_back(std::make_shared<GuestNotifier>());
        observers_.push_back(std::make_shared<HousekeepingDepartment>());
        observers_.push_back(std::make_shared<AccountingDepartment>());
    }

    std::map<std::string, std::unique_ptr<RoomFactory>> factories_;
    std::vector<std::unique_ptr<Room>>                  rooms_;
    std::vector<std::unique_ptr<Booking>>               bookings_;
    std::vector<std::shared_ptr<BookingObserver>>       observers_;
    std::string storagePath_;
    int nextId_ = 1;

    static std::string lower(std::string text) {
        for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    }

    // One booking per line: id|guest|mobile|room|check-in|check-out|services|loyalty|status
    void save() const {
        if (storagePath_.empty()) return;
        std::ofstream out(storagePath_);
        for (const auto& b : bookings_) {
            std::string guest = b->getGuest();
            std::replace(guest.begin(), guest.end(), '|', ' ');
            std::string services;
            for (int s : b->getServices()) services += (services.empty() ? "" : " ") + std::to_string(s);
            out << b->getId() << '|' << guest << '|' << b->getPhone() << '|' << b->getRoom().getNumber() << '|'
                << b->getCheckIn().toString() << '|' << b->getCheckOut().toString() << '|' << services << '|'
                << (b->isLoyaltyMember() ? 1 : 0) << '|' << static_cast<int>(b->getStatus()) << '\n';
        }
    }

    int load() {
        std::ifstream in(storagePath_);
        if (!in) return 0;
        int count = 0;
        std::string line;
        while (std::getline(in, line)) {
            std::vector<std::string> f;
            std::stringstream parts(line);
            std::string field;
            while (std::getline(parts, field, '|')) f.push_back(field);
            if (f.size() == 8) f.push_back("");
            if (f.size() != 9) continue;
            try {
                int id = std::stoi(f[0]), status = std::stoi(f[8]);
                Room* room = findRoom(std::stoi(f[3]));
                Date checkIn, checkOut;
                if (!room || !Date::parse(f[4], checkIn) || !Date::parse(f[5], checkOut) || status < 0 || status > 4)
                    continue;
                std::vector<int> services;
                std::stringstream codes(f[6]);
                for (int code; codes >> code;) services.push_back(code);
                std::shared_ptr<PricingStrategy> pricing;
                if (f[7] == "1") pricing = std::make_shared<LoyaltyMemberPricing>();
                else             pricing = std::make_shared<RegularPricing>();
                auto booking = std::make_unique<Booking>(id, f[1], f[2], *room, checkIn, checkOut, services, pricing);
                for (const auto& o : observers_) booking->attach(o);
                booking->restoreStatus(static_cast<BookingStatus>(status));
                bookings_.push_back(std::move(booking));
                nextId_ = std::max(nextId_, id + 1);
                ++count;
            } catch (...) {
                continue;
            }
        }
        return count;
    }
};
