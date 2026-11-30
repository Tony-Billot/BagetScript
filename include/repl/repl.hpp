#include <fstream>
#include <string>
#include <filesystem>

class Interpreter;

class REPL
{
    public:
        void run();
        void run(const std::filesystem::path& file, bool debug = false);

    private:
        void execute(const std::string& source, Interpreter& interpreter);
};