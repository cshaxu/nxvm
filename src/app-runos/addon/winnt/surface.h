/* The MinGW miniport and NT DDK headers define overlapping bus types. */
PVOID runvbe_map_ram(PHYSICAL_ADDRESS address, ULONG bytes, BOOLEAN coherent);
void runvbe_unmap_ram(PVOID base, ULONG bytes);
