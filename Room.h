#pragma once
#include <string>

class Room {
public:
    Room(int number, double pricePerNight, int capacity, std::string view)
        : number_(number), pricePerNight_(pricePerNight), capacity_(capacity), view_(std::move(view)) {}
    virtual ~Room() = default;

    virtual std::string getType()     const = 0;
    virtual std::string getFeatures() const = 0;

    int         getNumber()        const { return number_; }
    double      getPricePerNight() const { return pricePerNight_; }
    int         getCapacity()      const { return capacity_; }
    std::string getView()          const { return view_; }
    std::string getDescription()   const { return getFeatures() + " " + view_ + "."; }

private:
    int         number_;
    double      pricePerNight_;
    int         capacity_;
    std::string view_;
};

class SingleRoom : public Room {
public:
    SingleRoom(int number, std::string view) : Room(number, 3500.0, 1, std::move(view)) {}
    std::string getType() const override { return "Single"; }
    std::string getFeatures() const override {
        return "Cozy room with a single bed, work desk, free Wi-Fi and a rain shower.";
    }
};

class DoubleRoom : public Room {
public:
    DoubleRoom(int number, std::string view) : Room(number, 5000.0, 2, std::move(view)) {}
    std::string getType() const override { return "Double"; }
    std::string getFeatures() const override {
        return "Spacious room with a queen-size bed, seating area, minibar and a private balcony.";
    }
};

class SuiteRoom : public Room {
public:
    SuiteRoom(int number, std::string view) : Room(number, 9500.0, 4, std::move(view)) {}
    std::string getType() const override { return "Suite"; }
    std::string getFeatures() const override {
        return "Luxury suite with a king-size bed, separate living room, bathtub, kitchenette and butler service.";
    }
};
