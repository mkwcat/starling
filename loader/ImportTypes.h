#pragma once

typedef enum TwmImportType {
    TWM_FUNCTION_IMPORT,
    TWM_FUNCTION_REPLACE,
    TWM_DATA_IMPORT,
} TwmImportType;

typedef struct TwmImportEntry {
    unsigned int  address;
    int*          stub;
    TwmImportType type;
} TwmImportEntry;
