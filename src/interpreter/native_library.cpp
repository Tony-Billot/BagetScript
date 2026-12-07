#include "interpreter/native_library.hpp"

#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

NativeLibrary::NativeLibrary(const std::filesystem::path& path)
{
#ifdef _WIN32
    handle = static_cast<void*>(LoadLibraryW(path.wstring().c_str()));
    if (!handle)
        throw std::runtime_error("impossible de charger '" + path.string() + "' (code " + std::to_string(GetLastError()) + ")");
#else
    handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle)
        throw std::runtime_error(dlerror());
#endif
}

NativeLibrary::~NativeLibrary()
{
#ifdef _WIN32
    FreeLibrary(static_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}

void* NativeLibrary::symbol(const std::string& name) const
{
#ifdef _WIN32
    return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(handle), name.c_str()));
#else
    return dlsym(handle, name.c_str());
#endif
}

std::string NativeLibrary::extension()
{
#if defined(_WIN32)
    return ".dll";
#elif defined(__APPLE__)
    return ".dylib";
#else
    return ".so";
#endif
}