#pragma once

/**
 * @file ModuleExport.h
 * @brief Export/import macros for Module DLL (Business Logic Layer)
 */

#if defined(_WIN32) || defined(_WIN64)
    #ifdef MODULE_EXPORTS
        #define MODULE_API __declspec(dllexport)
    #else
        #define MODULE_API __declspec(dllimport)
    #endif
#else
    #define MODULE_API
#endif