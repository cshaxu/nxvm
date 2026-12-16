# T600 first batch entry and exit measurements

Each row compares the owning pair immediately before and after its S.
Revision links in the [history](../../history/M5-T600-component-quality.md)
identify the deliveries. File and line counts include CMake and manifests.
The C/H estimate counts conventional function definitions, explicit return
keywords and branch points in source before macro expansion. Comments and
literals are excluded. Count if, for, while, case, ternary, logical AND
and logical OR. Peak is one plus decisions in the most complex function.
These are source measurements, not coverage, ABI or runtime counts.

## S1 app-my5160

Entry 242e3b256. [Review](t600-s1.md) and [verification](t600-s1.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 9 → 9 | 411 → 341 | 10 → 7 | 20 → 16 | 60 → 32 | 28 → 15 |
| test | 3 → 3 | 281 → 296 | 8 → 9 | 14 → 17 | 139 → 144 | 71 → 70 |

- CMakePresets.json +3/-3
- cmake/nxvm +1/-1
- src/app-my5160 +80/-150
- src/x86-nxvm +2/-2
- test/app-my5160 +31/-16

All code, test and build inputs +117/-172, net -55. Excludes releases and governance records.

## S2 app-my5170

Entry b10a13683. [Review](t600-s2.md) and [verification](t600-s2.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 8 → 8 | 355 → 315 | 8 → 6 | 16 → 12 | 68 → 58 | 48 → 45 |
| test | 9 → 9 | 723 → 720 | 22 → 22 | 39 → 37 | 252 → 243 | 85 → 84 |

- cmake/nxvm +16/-7
- src/app-my5170 +24/-64
- test/app-my5170 +146/-149
- test/x86-nxvm +61/-0

All code, test and build inputs +247/-220, net +27. Excludes releases and governance records.

## S3 app-mydeskpro386

Entry 1ed10b979. [Review](t600-s3.md) and [verification](t600-s3.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 19 → 19 | 1437 → 1395 | 59 → 55 | 102 → 98 | 192 → 188 | 17 → 17 |
| test | 39 → 39 | 8936 → 8908 | 149 → 147 | 290 → 286 | 2394 → 2382 | 251 → 251 |

- cmake/nxvm +56/-86
- src/app-mydeskpro386 +23/-65
- test/app-mydeskpro386 +799/-827
- test/x86-nxvm +160/-4

All code, test and build inputs +1038/-982, net +56. Excludes releases and governance records.

## S4 app-mynes

Entry fee4d4783. [Review](t600-s4.md) and [verification](t600-s4.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 36 → 36 | 6669 → 6596 | 250 → 246 | 558 → 540 | 1847 → 1807 | 410 → 410 |
| test | 65 → 68 | 7368 → 7264 | 233 → 234 | 167 → 171 | 981 → 977 | 112 → 112 |

- cmake/mynes +8/-10
- src/app-mynes +94/-167
- test/app-mynes +1675/-1779

All code, test and build inputs +1777/-1956, net -179. Excludes releases and governance records.

## S5 app-myob300

Entry 849c0942b. [Review](t600-s5.md) and [verification](t600-s5.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 17 → 18 | 1860 → 1861 | 77 → 76 | 144 → 144 | 271 → 270 | 20 → 20 |
| test | 4 → 4 | 1628 → 1632 | 37 → 37 | 41 → 41 | 198 → 198 | 36 → 36 |

- src/app-myob300 +54/-53
- test/app-myob300 +56/-52

All code, test and build inputs +110/-105, net +5. Excludes releases and governance records.

## S6 app-mypc110

Entry dfbcd2a29. [Review](t600-s6.md) and [verification](t600-s6.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 41 → 41 | 3898 → 3905 | 148 → 151 | 392 → 394 | 834 → 828 | 71 → 33 |
| test | 18 → 18 | 5571 → 5564 | 78 → 78 | 155 → 156 | 2385 → 2366 | 646 → 615 |

- src/app-mypc110 +89/-82
- test/app-mypc110 +133/-140
- test/x86-nxvm +23/-3

All code, test and build inputs +245/-225, net +20. Excludes releases and governance records.

## S7 app-myraidenii

Entry 684e0993e. [Review](t600-s7.md) and [verification](t600-s7.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 36 → 37 | 7837 → 7801 | 294 → 292 | 813 → 807 | 1607 → 1592 | 126 → 126 |
| test | 22 → 22 | 7960 → 7822 | 206 → 206 | 341 → 342 | 2825 → 2825 | 149 → 149 |

- src/app-myraidenii +105/-141
- test/app-myraidenii +204/-342

All code, test and build inputs +309/-483, net -174. Excludes releases and governance records.

## S8 app-nxvm

Entry 4d7b3800d. [Review](t600-s8.md) and [verification](t600-s8.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 30 → 30 | 3421 → 3382 | 13 → 11 | 24 → 21 | 89 → 80 | 34 → 33 |
| test | 72 → 72 | 9531 → 8258 | 293 → 271 | 677 → 614 | 2956 → 2534 | 119 → 119 |

- cmake/nxvm +53/-46
- src/app-nxvm +38/-77
- test/app-nxvm +651/-1924
- test/x86-nxvm +1395/-3

All code, test and build inputs +2137/-2050, net +87. Excludes releases and governance records.

## S9 app-runos

Entry 8f12c3a7f. [Review](t600-s9.md) and [verification](t600-s9.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 1 → 1 | 5 → 5 | 0 → 0 | 0 → 0 | 0 → 0 | 0 → 0 |
| test | 1 → 1 | 1 → 3 | 0 → 0 | 0 → 0 | 0 → 0 | 0 → 0 |
| other | 4 → 3 | 35 → 29 | 0 → 0 | 0 → 0 | 0 → 0 | 0 → 0 |

- app-runos/CMakeLists.txt +0/-1
- app-runos/cmake +0/-5
- app-runos/test +3/-1
- app-runos/tools +3/-3

All code, test and build inputs +6/-10, net -4. Excludes releases and governance records.

## S10 x86-core-base

Entry 3cce383cb. [Review](t600-s10.md) and [verification](t600-s10.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 43 → 43 | 7154 → 7097 | 254 → 253 | 622 → 618 | 1306 → 1297 | 55 → 55 |
| test | 9 → 10 | 1521 → 1551 | 55 → 57 | 89 → 91 | 380 → 381 | 35 → 35 |

- src/x86-core-base +31/-88
- test/x86-core-base +62/-32

All code, test and build inputs +93/-120, net -27. Excludes releases and governance records.

## S11 x86-core-soft

Entry efb8e72bd. [Review](t600-s11.md) and [verification](t600-s11.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 24 → 24 | 28943 → 28810 | 899 → 882 | 1389 → 1383 | 7930 → 7922 | 377 → 377 |
| test | 207 → 209 | 87414 → 87050 | 2338 → 2296 | 5714 → 5647 | 31658 → 31564 | 173 → 173 |

- cmake/nxvm +13/-14
- src/x86-core-soft +101/-234
- test/x86-core-soft +1306/-1670
- test/x86-nxvm +2/-85

All code, test and build inputs +1422/-2003, net -581. Excludes releases and governance records.

## S12 x86-core-whp

Entry f35593f5b. [Review](t600-s12.md) and [verification](t600-s12.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 8 → 8 | 1777 → 1776 | 68 → 69 | 214 → 220 | 449 → 441 | 42 → 30 |
| test | 10 → 10 | 2658 → 2662 | 105 → 105 | 110 → 110 | 490 → 489 | 64 → 64 |

- src/x86-core-whp +37/-38
- test/x86-core-whp +7/-3

All code, test and build inputs +44/-41, net +3. Excludes releases and governance records.

## S13 x86-nxvm

Entry 93c93f19f. [Review](t600-s13.md) and [verification](t600-s13.json).

| Scope | Files | Lines | Functions | Returns | Decisions | Peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| src | 167 → 167 | 29252 → 29007 | 1223 → 1219 | 2620 → 2581 | 6356 → 6276 | 66 → 66 |
| test | 321 → 327 | 74196 → 74233 | 2003 → 2002 | 3527 → 3530 | 19533 → 19527 | 280 → 280 |

- cmake/nxvm +25/-16
- src/x86-nxvm +415/-660
- test/app-my5170 +3/-3
- test/app-mydeskpro386 +2/-2
- test/x86-nxvm +586/-549

All code, test and build inputs +1031/-1230, net -199. Excludes releases and governance records.
