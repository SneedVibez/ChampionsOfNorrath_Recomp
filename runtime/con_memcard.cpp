// The memory card's file descriptors. The game has one card file open at a time and takes sceMcOpen's result as an error
// code (serviceResult, 0x25c350: anything but 0 drops the rest of the save) and sceMcOpen's return, 0, as the descriptor.
// Both hold on the PS2, whose card driver gives a file the lowest free descriptor, from 0.
#include "con_memcard.h"

#include "bozo/context.h"
#include "bozo/libs/libraries.h"

namespace con::memcard
{
    namespace
    {
        constexpr uint32_t kMcOpen = 0x002e0f78u;

        void mcOpen(uint8_t *, R5900Context *ctx, Runtime *rt)
        {
            auto &card = bozo::port::libraries(rt).mc;
            card.nextDescriptor = 0;
            while (card.files.count(card.nextDescriptor))
                ++card.nextDescriptor;
            bozo::port::callLibrary(rt, ctx, kMcOpen);
        }
    }

    void install(bozo::port::Registry &runtime) { runtime.registerFunction(kMcOpen, &mcOpen); }
}
