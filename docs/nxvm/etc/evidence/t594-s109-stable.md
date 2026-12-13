# T594 S109 Standard-speed setup comparison

[Runs](t594-s109-stable.json) compare the S105 release at b518a2c46 (A)
with S108 at a287ba9bc (B). All 20 hidden Console launches reported
`Speed: standard` before start. Verified release SHA-256 against the S105
and S108 receipts, original media against S106, and disposable INIs
against assets with only Window presentation changed to Console where
needed. Each run used isolated media. No firmware prompt was answered.

Measure from submitting start to the beginning of the first one-second
interval of unchanged visible welcome text including the Enter prompt.
The confirmation second is excluded. Poll every 12 ms with GetTickCount.
The two widths ran concurrently on separate fixed logical processors.
Within each width run serially, x64 AB, BA, AB in machine order below,
x86 opposite. The r runs reverse each order for 5170 and DeskPro.

| Machine | Width | First A to B, seconds | Reverse A to B, seconds |
| --- | --- | --- | --- |
| My5160 | x64 | 35.297 to 35.297 | Unrepeated |
| My5160 | x86 | 35.297 to 35.297 | Unrepeated |
| My5170 | x64 | 25.453 to 19.657 | 18.187 to 18.641 |
| My5170 | x86 | 29.750 to 32.031 | 26.828 to 28.547 |
| MyDeskPro386 | x64 | 72.484 to 65.640 | 79.937 to 63.640 |
| MyDeskPro386 | x86 | 90.797 to 99.454 | 97.656 to 108.406 |

My5160 was unchanged within sampling resolution. The My5170 x64 sign
changed. My5170 x86 averaged 2.000 s slower even though the reverse pair
used nearly identical process cycles at the Enter prompt (51.70 vs
51.58 billion). DeskPro x64 averaged 11.571 s faster and x86 9.704 s
slower. Investigate x86 before claiming a gain across widths. These
short series cannot isolate PIT cost or rule out host variation.

After confirmation inject Enter once. All four My5160 runs reached
the default settings page. All 16 other runs still showed the same
text after 12 seconds. DeskPro lacked the footer in both releases.
A null next_ms records no confirmed transition. Physical input, Window
presentation and readiness on those two machines remain unverified.
No source or release change and no repeat of S108 full qualification.
