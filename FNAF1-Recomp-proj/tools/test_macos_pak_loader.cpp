#include "PakLoader.h"

int main()
{
    fnaf::PakLoader loader;
    int device = 0;
    if (loader.LoadStreaming("unused.pak", &device)) return 1;
    if (loader.IsStreaming()) return 1;
    return 0;
}
