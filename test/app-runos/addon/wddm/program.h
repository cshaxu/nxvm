/* vs_2_0: pass position and texture coordinates through. */
static const UINT app_runos_test_addon_wddm_vs[] = {
    D3DVS_VERSION(2, 0),
    0x0200001f, 0x80000000, 0x900f0000,
    0x0200001f, 0x80000005, 0x900f0001,
    0x02000001, 0xc00f0000, 0x90e40000,
    0x02000001, 0xe0030000, 0x90e40001,
    D3DSIO_END
};
/* ps_2_0: sample s0 and modulate by c0. */
static UINT app_runos_test_addon_wddm_ps[] = {
    D3DPS_VERSION(2, 0),
    D3DSHADER_COMMENT(1), 0,
    0x0200001f, 0x80000000, 0xb0030000,
    0x0200001f, 0x90000000, 0xa00f0800,
    0x03000042, 0x800f0000, 0xb0e40000, 0xa0e40800,
    0x03000005, 0x800f0001, 0x80e40000, 0xa0e40000,
    0x02000001, 0x800f0800, 0x80e40001,
    D3DSIO_END
};
