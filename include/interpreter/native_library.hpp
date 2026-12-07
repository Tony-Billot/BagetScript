#pragma once

#include <filesystem>
#include <string>

class NativeLibrary
{
    public:
        explicit NativeLibrary(const std::filesystem::path& path);
        ~NativeLibrary();
        NativeLibrary(const NativeLibrary&) = delete;
        NativeLibrary& operator=(const NativeLibrary&) = delete;
        void* symbol(const std::string& name) const;
        static std::string extension();

    private:
        void* handle = nullptr;
};