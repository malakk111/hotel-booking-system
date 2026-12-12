#pragma once
#include <memory>
#include <string>
#include "Room.h"

// Factory Method pattern
class RoomFactory {
public:
    virtual ~RoomFactory() = default;
    virtual std::unique_ptr<Room> createRoom(int number, const std::string& view) const = 0;
};

class SingleRoomFactory : public RoomFactory {
public:
    std::unique_ptr<Room> createRoom(int number, const std::string& view) const override {
        return std::make_unique<SingleRoom>(number, view);
    }
};

class DoubleRoomFactory : public RoomFactory {
public:
    std::unique_ptr<Room> createRoom(int number, const std::string& view) const override {
        return std::make_unique<DoubleRoom>(number, view);
    }
};

class SuiteRoomFactory : public RoomFactory {
public:
    std::unique_ptr<Room> createRoom(int number, const std::string& view) const override {
        return std::make_unique<SuiteRoom>(number, view);
    }
};
