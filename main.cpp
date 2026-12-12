#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "Date.h"
#include "HotelManager.h"
#include "Money.h"

static void exitOnEof() {
    if (std::cin.eof()) { std::cout << "\nGoodbye!\n"; std::exit(0); }
}

static int readInt(const std::string& prompt, int min, int max) {
    while (true) {
        std::cout << prompt;
        int value;
        if (std::cin >> value && value >= min && value <= max) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        exitOnEof();
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  Please enter a number between " << min << " and " << max << ".\n";
    }
}

static std::string readLine(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) exitOnEof();
        if (!line.empty()) return line;
    }
}

static std::vector<int> readChoices(const std::string& prompt, int min, int max) {
    while (true) {
        std::string line = readLine(prompt);
        for (char& c : line) if (c == ',') c = ' ';
        std::istringstream in(line);
        std::vector<int> result;
        std::string token;
        bool valid = true;
        while (in >> token) {
            if (token.size() > 3 || token.find_first_not_of("0123456789") != std::string::npos) {
                valid = false; break;
            }
            int value = std::stoi(token);
            if (value == 0) continue;
            if (value < min || value > max) { valid = false; break; }
            if (std::find(result.begin(), result.end(), value) == result.end())
                result.push_back(value);
        }
        if (valid) return result;
        std::cout << "  Please enter numbers from " << min << " to " << max
                  << " separated by spaces, or 0 for none.\n";
    }
}

static Date readDate(const std::string& prompt) {
    while (true) {
        Date d;
        if (Date::parse(readLine(prompt), d)) return d;
        std::cout << "  Invalid date. Use YYYY-MM-DD, for example 2026-12-20.\n";
    }
}

static void readStay(Date& checkIn, Date& checkOut) {
    Date today = Date::today();
    while (true) {
        checkIn = readDate("Check-in date  (YYYY-MM-DD): ");
        if (checkIn >= today) break;
        std::cout << "  Check-in cannot be in the past (today is " << today.toString() << ").\n";
    }
    while (true) {
        checkOut = readDate("Check-out date (YYYY-MM-DD): ");
        int nights = nightsBetween(checkIn, checkOut);
        if (nights < 1)       std::cout << "  Check-out must be after check-in.\n";
        else if (nights > 30) std::cout << "  The maximum stay is 30 nights.\n";
        else break;
    }
}

static void checkAvailability(HotelManager& hotel) {
    Date checkIn, checkOut;
    std::cout << "\n";
    readStay(checkIn, checkOut);
    hotel.listRoomsForDates(checkIn, checkOut);
}

static void makeBooking(HotelManager& hotel) {
    std::string guest = readLine("\nGuest name: ");
    Date checkIn, checkOut;
    readStay(checkIn, checkOut);

    if (hotel.countAvailableRooms(checkIn, checkOut) == 0) {
        std::cout << "\nSorry, no rooms are available from " << checkIn.toString()
                  << " to " << checkOut.toString() << ".\n";
        return;
    }
    hotel.listRoomsForDates(checkIn, checkOut);

    Room* room = nullptr;
    while (!room) {
        int number = readInt("Room number: ", 1, 9999);
        Room* r = hotel.findRoom(number);
        const Booking* conflict = r ? hotel.findConflict(number, checkIn, checkOut) : nullptr;
        if (!r)
            std::cout << "  Room " << number << " does not exist.\n";
        else if (conflict)
            std::cout << "  Sorry, Room " << number << " is not available from " << checkIn.toString()
                      << " to " << checkOut.toString() << ".\n  It is already booked from "
                      << conflict->getCheckIn().toString() << " to "
                      << conflict->getCheckOut().toString() << ". Please choose another room.\n";
        else
            room = r;
    }
    std::cout << "\nRoom " << room->getNumber() << " (" << room->getType() << "): "
              << room->getDescription() << "\n";

    std::unique_ptr<Reservation> reservation =
        std::make_unique<BasicReservation>(*room, checkIn, checkOut);
    std::cout << "\nRoom only: " << reservation->getDescription()
              << " = " << money(reservation->getCost()) << " EGP\n"
              << "Extra services (you can choose more than one):\n"
              << "  1) Breakfast       (" << money(BreakfastDecorator::PRICE_PER_NIGHT) << " EGP / night)\n"
              << "  2) Spa access      (" << money(SpaDecorator::PRICE) << " EGP)\n"
              << "  3) Airport pickup  (" << money(AirportPickupDecorator::PRICE) << " EGP)\n"
              << "  4) Late checkout   (" << money(LateCheckoutDecorator::PRICE) << " EGP)\n"
              << "  0) No extras\n";
    std::vector<int> services =
        readChoices("Enter the numbers separated by spaces (e.g. 1 3 4): ", 1, 4);
    for (int s : services) {
        switch (s) {
            case 1: reservation = std::make_unique<BreakfastDecorator>(std::move(reservation)); break;
            case 2: reservation = std::make_unique<SpaDecorator>(std::move(reservation)); break;
            case 3: reservation = std::make_unique<AirportPickupDecorator>(std::move(reservation)); break;
            case 4: reservation = std::make_unique<LateCheckoutDecorator>(std::move(reservation)); break;
        }
    }
    std::cout << "Selected : " << reservation->getDescription()
              << " = " << money(reservation->getCost()) << " EGP\n";

    std::shared_ptr<PricingStrategy> pricing;
    if (readInt("\nIs the guest a loyalty member? (1 = yes, 15% discount / 0 = no): ", 0, 1) == 1)
        pricing = std::make_shared<LoyaltyMemberPricing>();
    else
        pricing = std::make_shared<RegularPricing>();

    std::cout << "\n----------------------------------------\n"
              << "Guest     : " << guest << "\n"
              << "Check-in  : " << checkIn.toString() << "\n"
              << "Check-out : " << checkOut.toString() << "\n"
              << "Details   : " << reservation->getDescription() << "\n"
              << "Subtotal  : " << money(reservation->getCost()) << " EGP\n"
              << "Pricing   : " << pricing->getName() << "\n"
              << "Total     : " << money(pricing->apply(reservation->getCost())) << " EGP\n"
              << "----------------------------------------\n";

    if (readInt("Confirm and pay? (1 = yes, 0 = no): ", 0, 1) == 0) {
        std::cout << "Booking discarded.\n";
        return;
    }

    std::cout << "\nPayment method:\n  1) Cash\n  2) Credit card\n  3) Mobile wallet\n";
    std::unique_ptr<PaymentStrategy> payment;
    switch (readInt("Choice: ", 1, 3)) {
        case 1: payment = std::make_unique<CashPayment>(); break;
        case 2: payment = std::make_unique<CreditCardPayment>(); break;
        case 3: payment = std::make_unique<MobileWalletPayment>(); break;
    }

    Booking* booking = hotel.createBooking(guest, *room, checkIn, checkOut, std::move(reservation), pricing);
    std::cout << "\nBooking #" << booking->getId() << " created.\n";
    hotel.confirmBooking(booking->getId(), *payment);
}

static void viewBookingDetails(HotelManager& hotel) {
    Booking* b = hotel.findBooking(readInt("Booking ID: ", 1, 100000));
    if (b) b->printSummary();
    else   std::cout << "  Booking not found.\n";
}

static void changeStatus(HotelManager& hotel, int action) {
    int id = readInt("Booking ID: ", 1, 100000);
    bool ok = false;
    std::cout << "\n";
    switch (action) {
        case 1: ok = hotel.checkIn(id);       break;
        case 2: ok = hotel.checkOut(id);      break;
        case 3: ok = hotel.cancelBooking(id); break;
    }
    if (!ok) {
        const char* need[] = {"", "Confirmed", "Checked in", "Pending or Confirmed"};
        std::cout << "  Not possible: booking not found or its status is not "
                  << need[action] << ".\n";
    }
}

int main() {
    HotelManager& hotel = HotelManager::getInstance();

    hotel.addDefaultRooms();

    std::cout << "========================================\n"
              << "      Welcome to the Nile View Hotel\n"
              << "      Today is " << Date::today().toString() << "\n"
              << "========================================\n";

    while (true) {
        std::cout << "\n=============== MAIN MENU ===============\n"
                  << "  1) View all rooms\n"
                  << "  2) Check availability for dates\n"
                  << "  3) Make a booking\n"
                  << "  4) View all bookings\n"
                  << "  5) View booking details\n"
                  << "  6) Check in\n"
                  << "  7) Check out\n"
                  << "  8) Cancel booking\n"
                  << "  0) Exit\n";
        switch (readInt("Choice: ", 0, 8)) {
            case 1: hotel.listRooms();           break;
            case 2: checkAvailability(hotel);    break;
            case 3: makeBooking(hotel);          break;
            case 4: hotel.listBookings();        break;
            case 5: viewBookingDetails(hotel);   break;
            case 6: changeStatus(hotel, 1);      break;
            case 7: changeStatus(hotel, 2);      break;
            case 8: changeStatus(hotel, 3);      break;
            case 0: std::cout << "Goodbye!\n";   return 0;
        }
    }
}
