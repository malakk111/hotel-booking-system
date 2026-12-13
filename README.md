# Hotel Booking System — C++ (Design Patterns Project)

## The real-world problem
A hotel needs to manage different room types, let guests book rooms with optional extra services, apply different pricing plans, accept several payment methods, and keep the guest and the hotel departments (housekeeping, accounting) informed whenever a booking changes.

## Two versions, same design
| Program | File | What it is |
|---|---|---|
| **GUI** | `gui_main.cpp` | Windows app built with the Win32 API, with four pages: **Dashboard** (numbers for today, upcoming stays, rooms tonight, and a Recent activity panel that shows what the observers receive), **New booking** (form, room description, live price summary), **Bookings** (select any booking to check it in, check it out or cancel it) and **Rooms** (every room with its description and upcoming stays) |
| **Console** | `main.cpp` | Text menu version of the same system |

Both use the same classes (`HotelManager`, `Booking`, the factories, decorators, strategies and observers). Only the user interface is different, which also shows that the design is independent of the screen.

## Rooms and prices
| Room type | Price per night | Guests |
|---|---|---|
| Single | 3,500 EGP | 1 |
| Double | 5,000 EGP | 2 |
| Suite | 9,500 EGP | 4 |

Extra services: breakfast 450 EGP per night, spa 1,200 EGP, airport pickup 900 EGP, late checkout 600 EGP. Loyalty members get 15% off the total.
Prices are set in one place each: room prices in `Room.h`, extra service prices in `Reservation.h`.

Each room type describes its own features (`getFeatures()` in `SingleRoom`, `DoubleRoom`, `SuiteRoom`), and each room is created with its view, so every room has its own description, for example *"Luxury suite with a king-size bed, separate living room, bathtub, kitchenette and butler service. Nile view."*

## Customers and saved bookings
Every booking stores the guest's mobile number. When the reception types a number, the system looks it up in the earlier bookings: a returning customer is recognized, the name is filled in, and the 15% loyalty discount (Strategy pattern) is applied automatically. The Bookings page can be searched by name or mobile number.

Bookings are saved to `bookings.csv` after every change and loaded again when the program starts, so returning customers are recognized in later sessions too.

## Booking dates
Every booking has a check-in and a check-out date. A room is only booked for the nights between them, so the same room can have several bookings on different dates. When someone tries to book a room on dates that overlap an active booking (Pending, Confirmed or Checked in), the system refuses and shows which dates the room is already booked for. Two stays overlap when `newCheckIn < existingCheckOut` and `existingCheckIn < newCheckOut`, so a guest can check in on the same day the previous guest checks out. Check-in cannot be in the past and a stay is 1 to 30 nights.

## Files
| File | Contents | Pattern |
|---|---|---|
| `Date.h` | Calendar date: parsing, comparing, nights between two dates | — |
| `Money.h` | Formats prices (4,200 instead of 4200.00) | — |
| `Room.h` | Room base class + Single / Double / Suite | (products of Factory Method) |
| `RoomFactory.h` | RoomFactory + one concrete factory per room type | Factory Method |
| `Reservation.h` | Basic reservation + service decorators | Decorator |
| `Strategies.h` | Pricing strategies + payment strategies | Strategy |
| `Observer.h` | Booking status, observer interface, subject, 3 departments | Observer |
| `Booking.h` | Booking (subject, holds decorated reservation + pricing strategy) | Observer / Decorator / Strategy |
| `HotelManager.h` | Central manager of rooms and bookings, customer lookup, saving and loading | Singleton |
| `main.cpp` | Console menu | — |
| `gui_main.cpp` | Windows GUI (Win32 API) | — |

---

## Pattern justification

### 1. Singleton — `HotelManager`
**Design problem:** All rooms and bookings must live in one place. If different parts of the program could create their own manager, each would have its own list of rooms, and the same room could be booked twice.
**Without the pattern:** a global variable (anyone can replace it) or passing the manager object through every function. With dates this matters even more: the overlap check only works if every booking is in the same list.
**How it solves it:** the constructor is private, copying is deleted, and `getInstance()` always returns the same single object, so every part of the system sees the same rooms and bookings.

### 2. Factory Method — `RoomFactory` and its subclasses
**Design problem:** The hotel has several room types, and more may be added later (e.g. Family Room). Code that adds rooms should not depend on every concrete room class.
**Without the pattern:** `if (type == "Single") new SingleRoom(...) else if (type == "Double") ...` repeated wherever rooms are created. Every new room type means editing that code (violates the Open/Closed Principle).
**How it solves it:** `RoomFactory` declares `createRoom()`, and each concrete factory decides which room class to create. `HotelManager` only calls `createRoom()` on the right factory. A new room type needs only a new Room subclass and a new factory.

### 3. Decorator — `ServiceDecorator` and its subclasses
**Design problem:** A guest can add any combination of extras (breakfast, spa, airport pickup, late checkout), and each one changes the price and the description.
**Without the pattern:** a subclass for every combination (`RoomWithBreakfast`, `RoomWithBreakfastAndSpa`, ...): 4 extras give 16 combinations (class explosion). Or one class full of boolean flags that must change every time a service is added.
**How it solves it:** each extra wraps the reservation at runtime and adds its own cost and text, then forwards the call to the object it wraps. Extras can be stacked in any order, and a new extra is just one new class.

### 4. Strategy — `PricingStrategy` and `PaymentStrategy`
**Design problem:** The way the final price is calculated (regular customer, or loyalty member with 15% off) and the way the guest pays (cash, card, wallet) vary independently and are chosen at runtime. Later the hotel may add more rules (corporate rate, early-bird offer) without touching the booking code.
**Without the pattern:** large `if/else` or `switch` blocks inside the booking class, and every new plan or payment method means changing and retesting that class.
**How it solves it:** each algorithm is its own class behind a common interface. The booking holds a pointer to a `PricingStrategy` and the manager accepts any `PaymentStrategy`, so they can be swapped without touching the booking code.

### 5. Observer — `Booking` (subject) and the departments (observers)
**Design problem:** When a booking changes status (Confirmed, Checked in, Checked out, Cancelled), several parties must react: the guest gets a message, housekeeping prepares or cleans the room, and accounting records a payment or a refund. In the GUI their messages appear in the Recent activity panel on the dashboard.
**Without the pattern:** the booking class calls each department directly, so it is tightly coupled to all of them, and adding a new department (e.g. a loyalty-points service) means editing `Booking`.
**How it solves it:** observers register with the booking, and the booking simply calls `notify()` when its status changes. It does not know who is listening or what they do. New observers can be added without changing `Booking`.

---

## Booking lifecycle
```
Pending ──pay──> Confirmed ──> Checked in ──> Checked out
   │                 │
   └──── Cancelled <─┘
```

## Example (console)
```
Check-in date  (YYYY-MM-DD): 2026-12-21
Check-out date (YYYY-MM-DD): 2026-12-22
Room number: 301
  Sorry, Room 301 is not available from 2026-12-21 to 2026-12-22.
  It is already booked from 2026-12-20 to 2026-12-23. Please choose another room.

  [Guest SMS]     Dear Sara, your booking #1 (Room 301, 2026-12-20 to 2026-12-23) is now: Confirmed
  [Housekeeping]  Prepare Room 301 for arrival on 2026-12-20.
  [Accounting]    Recorded payment of 26,392.50 EGP. Total revenue: 26,392.50 EGP
```
