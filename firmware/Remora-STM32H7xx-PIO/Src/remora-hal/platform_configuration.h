#ifndef PLATFORM_CONFIGURATION_H
#define PLATFORM_CONFIGURATION_H

#include "stm32h7xx.h"

#include <cstdint>

extern "C" {
    extern const uint8_t _ls_json_upload_start;
    extern const uint8_t _ls_json_upload_end;
    extern const uint8_t _ls_json_storage_start;
    extern const uint8_t _ls_json_storage_end;
    extern const uint8_t _ls_json_upload_sector;
    extern const uint8_t _ls_json_storage_sector;
    extern const uint8_t _ls_json_upload_bank;
    extern const uint8_t _ls_json_storage_bank;
}

namespace Platform_Config {
    const std::uintptr_t JSON_upload_start_address  = reinterpret_cast<std::uintptr_t>(&_ls_json_upload_start);
    const std::uintptr_t JSON_upload_end_address    = reinterpret_cast<std::uintptr_t>(&_ls_json_upload_end);

    const std::uintptr_t JSON_storage_start_address = reinterpret_cast<std::uintptr_t>(&_ls_json_storage_start);
    const std::uintptr_t JSON_storage_end_address   = reinterpret_cast<std::uintptr_t>(&_ls_json_storage_end);

    const uint32_t JSON_Config_Upload_Sector        = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(&_ls_json_upload_sector));
    const uint32_t JSON_Config_Storage_Sector       = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(&_ls_json_storage_sector));
    const uint32_t JSON_Config_Upload_Bank          = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(&_ls_json_upload_bank));
    const uint32_t JSON_Config_Storage_Bank         = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(&_ls_json_storage_bank));
}

#endif // PLATFORM_CONFIGURATION_H
