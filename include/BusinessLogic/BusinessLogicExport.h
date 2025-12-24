#pragma once

/**
 * @file BusinessLogicExport.h
 * @brief Export/import macros for BusinessLogic DLL
 */

#if defined(_WIN32) || defined(_WIN64)
    #ifdef BUSINESSLOGIC_EXPORTS
        #define BUSINESSLOGIC_API __declspec(dllexport)
    #else
        #define BUSINESSLOGIC_API __declspec(dllimport)
    #endif
#else
    #define BUSINESSLOGIC_API
#endif