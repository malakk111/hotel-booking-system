#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Date.h"
#include "Room.h"

// Decorator pattern

// Component
class Reservation {
public:
    virtual ~Reservation() = default;
    virtual std::string getDescription() const = 0;
    virtual double      getCost()        const = 0;
    virtual int         getNights()      const = 0;
};

// Concrete component
class BasicReservation : public Reservation {
public:
    BasicReservation(const Room& room, const Date& checkIn, const Date& checkOut)
        : room_(room), checkIn_(checkIn), checkOut_(checkOut) {}

    std::string getDescription() const override {
        return room_.getType() + " Room #" + std::to_string(room_.getNumber()) +
               " x " + std::to_string(getNights()) + " night(s)";
    }
    double getCost()   const override { return room_.getPricePerNight() * getNights(); }
    int    getNights() const override { return nightsBetween(checkIn_, checkOut_); }

private:
    const Room& room_;
    Date checkIn_;
    Date checkOut_;
};

// Decorator
class ServiceDecorator : public Reservation {
public:
    explicit ServiceDecorator(std::unique_ptr<Reservation> inner) : inner_(std::move(inner)) {}
    std::string getDescription() const override { return inner_->getDescription(); }
    double      getCost()        const override { return inner_->getCost(); }
    int         getNights()      const override { return inner_->getNights(); }

protected:
    std::unique_ptr<Reservation> inner_;
};

// Concrete decorators
class BreakfastDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE_PER_NIGHT = 450.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Breakfast"; }
    double getCost() const override { return inner_->getCost() + PRICE_PER_NIGHT * getNights(); }
};

class SpaDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 1200.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Spa"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};

class AirportPickupDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 900.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Airport pickup"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};

class LateCheckoutDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 600.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Late checkout"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};

// Services: 1 breakfast, 2 spa, 3 airport pickup, 4 late checkout
inline std::unique_ptr<Reservation> makeReservation(const Room& room, const Date& checkIn, const Date& checkOut,
                                                    const std::vector<int>& services) {
    std::unique_ptr<Reservation> r = std::make_unique<BasicReservation>(room, checkIn, checkOut);
    for (int s : services) {
        switch (s) {
            case 1: r = std::make_unique<BreakfastDecorator>(std::move(r)); break;
            case 2: r = std::make_unique<SpaDecorator>(std::move(r)); break;
            case 3: r = std::make_unique<AirportPickupDecorator>(std::move(r)); break;
            case 4: r = std::make_unique<LateCheckoutDecorator>(std::move(r)); break;
        }
    }
    return r;
}
