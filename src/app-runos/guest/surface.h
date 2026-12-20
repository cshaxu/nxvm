/* The MinGW miniport and NT DDK headers define overlapping bus types. */
PVOID runvid_map_ram(PHYSICAL_ADDRESS address, ULONG bytes);
void runvid_unmap_ram(PVOID base, ULONG bytes);
