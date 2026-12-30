/* The MinGW miniport and NT DDK headers define overlapping bus types. */
PVOID dll_runos_addon_winnt_map_ram(PHYSICAL_ADDRESS address, ULONG bytes, BOOLEAN coherent);
void dll_runos_addon_winnt_unmap_ram(PVOID base, ULONG bytes);
