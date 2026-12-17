// The memory card's file descriptors. The game has one card file open at a time and takes sceMcOpen's result as an error
// code (serviceResult, 0x25c350: anything but 0 drops the rest of the save) and sceMcOpen's return, 0, as the descriptor.
// Both hold on the PS2, whose card driver gives a file the lowest free descriptor, from 0.
#include "con_memcard.h"

#include "bozo/context.h"
#include "bozo/libs/libraries.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <string>

namespace con::memcard
{
    namespace
    {
        constexpr uint32_t kMcOpen = 0x002e0f78u, kMcGetDir = 0x002e18b0u, kMcClose = 0x002e10d8u;
        constexpr int32_t kWritable = 2;

        // A file's date as the PS2's card has it: in Japan's time, which the game takes its own time zone from (sceScf's, 0
        // here), so nine hours on from the PC's local time.
        bool dateOf(const std::string &file, bozo::libs::McDate &date)
        {
            std::error_code error;
            const auto written = std::filesystem::last_write_time(file, error);
            if (error)
                return false;
            const auto system = std::chrono::time_point_cast<std::chrono::seconds>(std::chrono::file_clock::to_sys(written));
            const std::time_t seconds = std::time_t(system.time_since_epoch().count());
            const std::tm *local = std::localtime(&seconds);
            if (!local)
                return false;
            std::tm japan = *local;
            japan.tm_hour += 9;
            japan.tm_isdst = -1;
            if (std::mktime(&japan) == std::time_t(-1))
                return false;
            date.second = uint8_t(japan.tm_sec);
            date.minute = uint8_t(japan.tm_min);
            date.hour = uint8_t(japan.tm_hour);
            date.day = uint8_t(japan.tm_mday);
            date.month = uint8_t(japan.tm_mon + 1);
            date.year = uint16_t(japan.tm_year + 1900);
            return true;
        }

        void dateEntries(bozo::libs::McCard &card, const std::string &directory)
        {
            for (const std::string &path : card.list(directory))
                if (auto *entry = card.find(path)) {
                    if (bozo::libs::McDate date; dateOf(card.hostDirectory() + "/" + path, date))
                        entry->modified = date;
                    if (entry->directory)
                        dateEntries(card, path);
                }
        }

        // The card's library gives every entry one fixed date. Played on the PC's clock, a file has the date it was
        // written. Not as the date it was made, which with its name is how the game knows its quick load (0x25bd48).
        void mcGetDir(uint8_t *, R5900Context *ctx, Runtime *rt)
        {
            auto &libraries = bozo::port::libraries(rt);
            if (libraries.cd.hostClock)
                for (auto &card : libraries.mc.cards)
                    if (!card.hostDirectory().empty())
                        dateEntries(card, "");
            bozo::port::callLibrary(rt, ctx, kMcGetDir);
        }

        void mcOpen(uint8_t *, R5900Context *ctx, Runtime *rt)
        {
            auto &card = bozo::port::libraries(rt).mc;
            card.nextDescriptor = 0;
            while (card.files.count(card.nextDescriptor))
                ++card.nextDescriptor;
            bozo::port::callLibrary(rt, ctx, kMcOpen);
        }

        // The card's library writes a file out again as it is closed, one only read too (each save, as the list of them opens):
        // that one keeps its date.
        void mcClose(uint8_t *, R5900Context *ctx, Runtime *rt)
        {
            auto &card = bozo::port::libraries(rt).mc;
            std::filesystem::path file;
            if (const auto open = card.files.find(int32_t(getRegU32(ctx, 4))); open != card.files.end() && !(open->second.mode & kWritable))
                if (const std::string &host = card.card(open->second.port).hostDirectory(); !host.empty())
                    file = std::filesystem::path(host) / open->second.path;
            std::error_code error;
            const auto written = file.empty() ? std::filesystem::file_time_type{} : std::filesystem::last_write_time(file, error);
            bozo::port::callLibrary(rt, ctx, kMcClose);
            if (!file.empty() && !error)
                std::filesystem::last_write_time(file, written, error);
        }
    }

    void install(bozo::port::Registry &runtime)
    {
        runtime.registerFunction(kMcOpen, &mcOpen);
        runtime.registerFunction(kMcGetDir, &mcGetDir);
        runtime.registerFunction(kMcClose, &mcClose);
    }
}
