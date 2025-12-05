#ifndef CFREQUENCYHELPER_H
#define CFREQUENCYHELPER_H

class CFrequencyHelper
{
private:
    CFrequencyHelper();
    ~CFrequencyHelper();

    static constexpr uint32_t sKnownBands[] = { 2407, 5000, 5950 };

public:
    static uint32_t Freq2Channel(uint64_t freqMHZ)
    {
        // Special legacy cases
        if (freqMHZ == 2484) return 14;       // Japan-only channel 14
        if (freqMHZ == 5935) return 2;        // Very old hardware quirk

        /* Main formula: try the three known offsets */
        for (uint32_t offset : sKnownBands)
        {
            if (freqMHZ > offset && 0 == ((freqMHZ - offset) % 5))
            {
                uint32_t chan = (freqMHZ - offset) / 5;
                if (chan >= 1)
                    return chan;
            }
        }

        // Future band? Still try to infer if it's on 5 MHz grid
        uint32_t base = (freqMHZ / 1000) * 1000;  // round down to nearest GHz
        uint32_t candidate;
        for (uint32_t offset = 0; offset < 1000; offset += 5)
        {
            candidate = base + offset;
            if (candidate < freqMHZ && 0 == ((freqMHZ - candidate) % 5))
            {
                int chan = (freqMHZ - candidate) / 5;
                if (chan >= 1)
                    return chan;
            }
        }

        return 0;  // not a standard channel
    }

    static uint32_t Freq2Band(uint32_t freqMHZ)
    {
        if (freqMHZ < 3000)  return 2400;
        if (freqMHZ < 5935)  return 5000;
        if (freqMHZ < 7200)  return 6000;
        if (freqMHZ > 50000) return 60000;
        return 0;
    }
};

#endif // CFREQUENCYHELPER_H
