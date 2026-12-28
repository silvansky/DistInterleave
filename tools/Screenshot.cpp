#include "PluginProcessor.h"
#include "tools/Shot.h"

int main(int argc, char** argv)
{
    return kit::shot<DistInterleaveProcessor>(argc, argv, { true, false });
}
