#pragma once

/**
 * @file DataLayerExport.h
 * @brief Export/import macros for DataLayer DLL
 */

#if defined(_WIN32) || defined(_WIN64)
    #ifdef DATALAYER_EXPORTS
        #define DATALAYER_API __declspec(dllexport)
    #else
        #define DATALAYER_API __declspec(dllimport)
    #endif
#else
    #define DATALAYER_API
#endif