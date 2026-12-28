#include "PluginProcessor.h"
#include "testing/Processor.h"

static void scenario(DistInterleaveProcessor&) {}

int main(int argc, char** argv)
{
    return kit::tests<DistInterleaveProcessor>(argc, argv, scenario);
}
