# App Utils

Optional shared application utilities. Apps compose these with other product policies.
The independent app-utils-ini target iterates records in a caller-owned buffer.
Only a leading semicolon after whitespace starts a comment. Hash and inline semicolon are data. Records are [section] or key=value. Outer double quotes preserve value whitespace. Products interpret section names, unknown keys, duplicates and errors. Media mode names belong to Lib Storage.

With Emulator Machine present, app-utils-snapshot connects synchronous state streams to Storage. Products decide when to save or load. The first nonempty write truncates the destination. A later failure may leave a partial file.
