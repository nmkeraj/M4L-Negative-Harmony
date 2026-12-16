// Checks nh::mapNote against the Max for Live device's output for every mode, root and note.
// Usage: nh_logic_test path/to/oracle.txt
#include "../Source/NegHarmony.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("usage: nh_logic_test oracle.txt\n"); return 2; }
    std::ifstream in (argv[1]);
    std::vector<int> expected;
    std::string line;
    while (std::getline (in, line))
    {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss (line);
        int v;
        while (ss >> v) expected.push_back (v);
    }
    if (expected.size() != 3 * 12 * 128) { std::printf ("oracle has %zu values\n", expected.size()); return 2; }

    int bad = 0, i = 0;
    for (int mode = 0; mode < 3; ++mode)
        for (int root = 0; root < 12; ++root)
            for (int n = 0; n < 128; ++n, ++i)
            {
                const int got = nh::mapNote (n, root, mode);
                if (got != expected[(size_t) i])
                {
                    if (bad < 10) std::printf ("mode %d root %d note %d: got %d, device gives %d\n", mode, root, n, got, expected[(size_t) i]);
                    ++bad;
                }
            }

    // Every output is the negative-harmony partner: same pitch class as 2*root + 7 - n.
    for (int mode = 0; mode < 3; ++mode)
        for (int root = 0; root < 12; ++root)
            for (int n = 0; n < 128; ++n)
                if (nh::mod12 (nh::mapNote (n, root, mode)) != nh::mod12 (2 * root + 7 - n)) ++bad;

    std::printf ("logic: %d of %d notes differ from the device\n", bad, 3 * 12 * 128);
    return bad == 0 ? 0 : 1;
}
