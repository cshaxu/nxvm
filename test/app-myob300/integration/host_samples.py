"""Optional AMD64 host-PC observations for the owned MyOB300 desktop probe.

This samples one CPU-active native thread, not guest state or inclusive cost.
It never writes thread context and resumes every successful suspension.
"""
import ctypes as C
from ctypes import wintypes as W
import struct
import time


class HostSamples:
    def __init__(self, kernel, process):
        if C.sizeof(C.c_void_p) != 8:
            raise RuntimeError('Host-PC sampling requires 64-bit Python and an x64 product')
        signatures = [
            ('CreateToolhelp32Snapshot', W.HANDLE, [W.DWORD, W.DWORD]),
            ('Thread32First', W.BOOL, [W.HANDLE, C.c_void_p]),
            ('Thread32Next', W.BOOL, [W.HANDLE, C.c_void_p]),
            ('OpenThread', W.HANDLE, [W.DWORD, W.BOOL, W.DWORD]),
            ('GetThreadTimes', W.BOOL, [W.HANDLE] + [C.POINTER(W.FILETIME)] * 4),
            ('SuspendThread', W.DWORD, [W.HANDLE]),
            ('ResumeThread', W.DWORD, [W.HANDLE]),
            ('GetThreadContext', W.BOOL, [W.HANDLE, C.c_void_p]),
            ('K32EnumProcessModules', W.BOOL, [W.HANDLE, C.c_void_p, W.DWORD, C.POINTER(W.DWORD)]),
        ]
        for name, result, args in signatures:
            fn = getattr(kernel, name)
            fn.restype, fn.argtypes = result, args
        modules, needed = (W.HMODULE * 256)(), W.DWORD()
        if not kernel.K32EnumProcessModules(process.handle, modules, C.sizeof(modules), C.byref(needed)):
            raise C.WinError(C.get_last_error())
        self.kernel, self.process, self.base = kernel, process, modules[0]
        self.handle, self.tid, self.rows = None, None, []
        self.failures, self.suspended_seconds = 0, 0.0
        # AMD64 CONTEXT_CONTROL: 16-byte alignment, flags at 48, RIP at 248.
        self.storage = C.create_string_buffer(1232 + 15)
        self.context = (C.addressof(self.storage) + 15) & ~15
        C.c_uint32.from_address(self.context + 48).value = 0x100001

    def choose_thread(self):
        snapshot = self.kernel.CreateToolhelp32Snapshot(4, 0)
        if snapshot == C.c_void_p(-1).value:
            raise C.WinError(C.get_last_error())
        entry = C.create_string_buffer(28)
        struct.pack_into('<I', entry, 0, 28)
        best = -1
        try:
            available = self.kernel.Thread32First(snapshot, entry)
            while available:
                tid, owner = struct.unpack_from('<II', entry, 8)
                if owner == self.process.pid:
                    handle = self.kernel.OpenThread(0x004a, False, tid)
                    if handle:
                        times = [W.FILETIME() for _ in range(4)]
                        valid = self.kernel.GetThreadTimes(handle, *[C.byref(t) for t in times])
                        cpu = sum((t.dwHighDateTime << 32) | t.dwLowDateTime for t in times[2:])
                        if valid and cpu > best:
                            self.close()
                            self.handle, self.tid, best = handle, tid, cpu
                        else:
                            self.kernel.CloseHandle(handle)
                available = self.kernel.Thread32Next(snapshot, entry)
        finally:
            self.kernel.CloseHandle(snapshot)
        if not self.handle:
            raise RuntimeError('No owned CPU-active thread available for sampling')

    def sample(self, elapsed_ms):
        if not self.handle:
            self.choose_thread()
        begin = time.perf_counter()
        if self.kernel.SuspendThread(self.handle) == 0xffffffff:
            self.failures += 1
            return
        try:
            if self.kernel.GetThreadContext(self.handle, self.context):
                rip = C.c_uint64.from_address(self.context + 248).value
                self.rows.append([elapsed_ms, rip - self.base])
            else:
                self.failures += 1
        finally:
            resumed = self.kernel.ResumeThread(self.handle)
            self.suspended_seconds += time.perf_counter() - begin
            if resumed == 0xffffffff:
                raise C.WinError(C.get_last_error())

    def close(self):
        if self.handle:
            self.kernel.CloseHandle(self.handle)
            self.handle = None
