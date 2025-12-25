#pragma once

/**
 * @file ModelExport.h
 * @brief Export/import macros for Model DLL (Data Layer)
 */

#if defined(_WIN32) || defined(_WIN64)
    #ifdef MODEL_EXPORTS
        #define MODEL_API __declspec(dllexport)
    #else
        #define MODEL_API __declspec(dllimport)
    #endif
#else
    #define MODEL_API
#endif