#include "TestSupport.hpp"
#include "core/Version.hpp"

int main()
{
    return voxelwave::test::run([] {
        voxelwave::test::require(voxelwave::version() == "0.1.0",
                                 "Core version must match the release baseline");
    });
}
