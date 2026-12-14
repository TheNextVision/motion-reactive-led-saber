#pragma once
extern bool testHasOtaPartition;
inline const void *esp_ota_get_next_update_partition(const void*) { return testHasOtaPartition ? &testHasOtaPartition : nullptr; }
