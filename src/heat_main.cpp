#include <iostream>
#include <string>

// Entry points supplied by the two existing solvers.
int heat_serial_main(int argc, char** argv);
int heat_strips_main(int argc, char** argv);
int heat_blocks_main(int argc, char** argv);

int main(int argc, char** argv) {
    std::string decomp = "serial";

    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--decomp") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for --decomp\n";
                return 1;
            }
            decomp = argv[++i];
        }
    }

    if (decomp == "serial")
        return heat_serial_main(argc, argv);

    if (decomp == "strips")
        return heat_strips_main(argc, argv);

    if (decomp == "blocks")
        return heat_blocks_main(argc, argv);

    std::cerr << "Unknown decomposition: " << decomp << "\n";
    return 1;
}
