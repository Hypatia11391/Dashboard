#include <iostream>

#include "src/dashboard.hpp"

int main(int argc, char* argv[])
{
    bool isSimulation = false;
    bool isWindowed = false;

    for (int i = 1; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--sim")
        {
            isSimulation = true;
            std::cout << "Starting in Simulation Mode\n";
        }

        else if (std::string(argv[i]) == "--windowed")
        {
            isWindowed = true;
        }

    }

    if (!isSimulation) std::cout << "Starting in Driver Station Mode\n";

    try
    {
        Dashboard app(DashboardCreateInfo{isSimulation, isWindowed});
        app.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Something went wrong in app.run()\n";
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
