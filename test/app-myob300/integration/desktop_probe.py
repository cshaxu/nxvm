"""Observe a real MyOB300 process on a private, never switched Win32 desktop.

This opt-in external-media diagnostic is not a unit test or a guest executor.
All writable inputs live in a newly created work directory. A pixel checkpoint
is an observation, not proof of identical guest instruction counts or timing.
"""
import argparse
import ctypes as C
from ctypes import wintypes as W
import configparser
import hashlib
import json
from pathlib import Path
import shutil
import struct
import time
import uuid
import zlib


class Startup(C.Structure):
    _fields_ = [('cb', W.DWORD), ('reserved', W.LPWSTR), ('desktop', W.LPWSTR),
                ('title', W.LPWSTR)] + [(n, W.DWORD) for n in
                ('x', 'y', 'width', 'height', 'cols', 'rows', 'fill', 'flags')] + [
                ('show', W.WORD), ('reserved_size', W.WORD), ('reserved_data', C.c_void_p),
                ('input', W.HANDLE), ('output', W.HANDLE), ('error', W.HANDLE)]


class Process(C.Structure):
    _fields_ = [('handle', W.HANDLE), ('thread', W.HANDLE),
                ('pid', W.DWORD), ('tid', W.DWORD)]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def png(path, width, height, pixels):
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    # The DIB is BGRA; normalize it to opaque RGBA before writing PNG.
    rgba = bytearray(pixels)
    rgba[0::4], rgba[2::4], rgba[3::4] = pixels[2::4], pixels[0::4], b'\xff' * (width * height)
    rows = b''.join(b'\0' + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack(
        '>IIBBBBB', width, height, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))


def native():
    kernel = C.WinDLL('kernel32', use_last_error=True)
    user = C.WinDLL('user32', use_last_error=True)
    gdi = C.WinDLL('gdi32', use_last_error=True)
    signatures = [
        (kernel, 'CreateProcessW', W.BOOL, [W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p,
         W.BOOL, W.DWORD, C.c_void_p, W.LPCWSTR, C.POINTER(Startup), C.POINTER(Process)]),
        (kernel, 'AttachConsole', W.BOOL, [W.DWORD]),
        (kernel, 'FreeConsole', W.BOOL, []),
        (kernel, 'CreateFileW', W.HANDLE, [W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p, W.DWORD, W.DWORD, W.HANDLE]),
        (kernel, 'WriteConsoleInputW', W.BOOL, [W.HANDLE, C.c_void_p, W.DWORD, C.POINTER(W.DWORD)]),
        (kernel, 'ReadConsoleOutputCharacterW', W.BOOL, [W.HANDLE, W.LPWSTR, W.DWORD, W.DWORD, C.POINTER(W.DWORD)]),
        (kernel, 'GetProcessTimes', W.BOOL, [W.HANDLE] + [C.POINTER(W.FILETIME)] * 4),
        (kernel, 'QueryProcessCycleTime', W.BOOL, [W.HANDLE, C.POINTER(C.c_ulonglong)]),
        (kernel, 'WaitForSingleObject', W.DWORD, [W.HANDLE, W.DWORD]),
        (kernel, 'GetExitCodeProcess', W.BOOL, [W.HANDLE, C.POINTER(W.DWORD)]),
        (kernel, 'TerminateProcess', W.BOOL, [W.HANDLE, W.UINT]),
        (kernel, 'CloseHandle', W.BOOL, [W.HANDLE]),
        (user, 'CreateDesktopW', W.HANDLE, [W.LPCWSTR, C.c_void_p, C.c_void_p, W.DWORD, W.DWORD, C.c_void_p]),
        (user, 'CloseDesktop', W.BOOL, [W.HANDLE]),
        (user, 'EnumDesktopWindows', W.BOOL, [W.HANDLE, C.c_void_p, W.LPARAM]),
        (user, 'GetWindowThreadProcessId', W.DWORD, [W.HWND, C.POINTER(W.DWORD)]),
        (user, 'GetWindowTextW', C.c_int, [W.HWND, W.LPWSTR, C.c_int]),
        (user, 'IsWindowVisible', W.BOOL, [W.HWND]),
        (user, 'PostMessageW', W.BOOL, [W.HWND, W.UINT, W.WPARAM, W.LPARAM]),
        (user, 'GetClientRect', W.BOOL, [W.HWND, C.POINTER(W.RECT)]),
        (user, 'GetDC', W.HDC, [W.HWND]),
        (user, 'ReleaseDC', C.c_int, [W.HWND, W.HDC]),
        (user, 'PrintWindow', W.BOOL, [W.HWND, W.HDC, W.UINT]),
        (gdi, 'GdiFlush', W.BOOL, []),
        (gdi, 'CreateCompatibleDC', W.HDC, [W.HDC]),
        (gdi, 'CreateDIBSection', W.HANDLE, [W.HDC, C.c_void_p, W.UINT, C.POINTER(C.c_void_p), W.HANDLE, W.DWORD]),
        (gdi, 'SelectObject', W.HANDLE, [W.HDC, W.HANDLE]),
        (gdi, 'DeleteObject', W.BOOL, [W.HANDLE]),
        (gdi, 'DeleteDC', W.BOOL, [W.HDC]),
    ]
    for dll, name, result, args in signatures:
        fn = getattr(dll, name)
        fn.restype, fn.argtypes = result, args
    return kernel, user, gdi


def require(value, operation):
    if not value:
        raise OSError(C.get_last_error(), operation)
    return value


def capture(user, gdi, window):
    rect = W.RECT()
    require(user.GetClientRect(window, C.byref(rect)), 'client rectangle')
    width, height = rect.right, rect.bottom
    if not (0 < width <= 2048 and 0 < height <= 1536):
        return None
    screen = require(user.GetDC(window), 'window DC')
    dc, bitmap, previous = None, None, None
    try:
        dc = require(gdi.CreateCompatibleDC(screen), 'capture DC')
        header = C.create_string_buffer(struct.pack('<IiiHHIIiiII', 40, width, -height,
            1, 32, 0, width * height * 4, 0, 0, 0, 0))
        bits = C.c_void_p()
        bitmap = require(gdi.CreateDIBSection(dc, header, 0, C.byref(bits), None, 0), 'capture DIB')
        previous = require(gdi.SelectObject(dc, bitmap), 'select capture DIB')
        require(user.PrintWindow(window, dc, 3), 'capture full client content')
        require(gdi.GdiFlush(), 'finish capture before reading DIB memory')
        return width, height, C.string_at(bits, width * height * 4)
    finally:
        if previous:
            gdi.SelectObject(dc, previous)
        if bitmap:
            gdi.DeleteObject(bitmap)
        if dc:
            gdi.DeleteDC(dc)
        user.ReleaseDC(window, screen)


def observe(args, executable):
    kernel, user, gdi = native()
    process = Process()
    desk = input_handle = output_handle = None
    sampler = None
    rows, result = [], {'endpoint': 'observation_limit'}
    invalid = C.c_void_p(-1).value
    try:
        name = 'nxvm-ob300-' + uuid.uuid4().hex
        desk = require(user.CreateDesktopW(name, None, None, 0, 0x01ff, None), 'private desktop')
        # The desktop is never switched to. SW_HIDE would also suppress the
        # product's first ShowWindow and make native client capture meaningless.
        startup = Startup(cb=C.sizeof(Startup), desktop=name)
        require(kernel.CreateProcessW(str(executable), None, None, None, False, 0x10,
            None, str(executable.parent), C.byref(startup), C.byref(process)), 'launch product')
        kernel.FreeConsole()
        deadline = time.monotonic() + 10
        while not kernel.AttachConsole(process.pid):
            if time.monotonic() >= deadline or kernel.WaitForSingleObject(process.handle, 0) == 0:
                raise RuntimeError('Product exited or Console attachment timed out')
            time.sleep(0.02)
        input_handle = kernel.CreateFileW('CONIN$', 0xc0000000, 3, None, 3, 0, None)
        output_handle = kernel.CreateFileW('CONOUT$', 0xc0000000, 3, None, 3, 0, None)
        if input_handle == invalid or output_handle == invalid:
            raise OSError(C.get_last_error(), 'private Console handles')

        def console_text():
            text, count = C.create_unicode_buffer(16384), W.DWORD()
            require(kernel.ReadConsoleOutputCharacterW(output_handle, text, 16383, 0,
                C.byref(count)), 'read Console')
            return text[:count.value]

        def command(text):
            for char in text + '\r':
                for pressed in (1, 0):
                    event = C.create_string_buffer(struct.pack('<H2xIHHHHI', 1, pressed,
                        1, 13 if char == '\r' else 0, 0, ord(char) if pressed else 0, 0))
                    count = W.DWORD()
                    require(kernel.WriteConsoleInputW(input_handle, event, 1, C.byref(count))
                        and count.value == 1, 'send monitor command')

        def window():
            found = []
            @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
            def visit(hwnd, unused):
                pid, title = W.DWORD(), C.create_unicode_buffer(256)
                user.GetWindowThreadProcessId(hwnd, C.byref(pid))
                user.GetWindowTextW(hwnd, title, len(title))
                if pid.value == process.pid and title.value.startswith('MyOB300 (') and user.IsWindowVisible(hwnd):
                    found.append((hwnd, title.value))
                return True
            C.set_last_error(0)
            if not user.EnumDesktopWindows(desk, visit, 0) and C.get_last_error():
                raise OSError(C.get_last_error(), 'enumerate private windows')
            return found[0] if found else (None, '')

        def wait(predicate, label, seconds=10):
            end = time.monotonic() + seconds
            while not predicate():
                if time.monotonic() >= end or kernel.WaitForSingleObject(process.handle, 0) == 0:
                    raise RuntimeError(label + ' failed or timed out')
                time.sleep(0.05)

        def counters():
            times, cycles = [W.FILETIME() for _ in range(4)], C.c_ulonglong()
            require(kernel.GetProcessTimes(process.handle, *[C.byref(t) for t in times]), 'process times')
            require(kernel.QueryProcessCycleTime(process.handle, C.byref(cycles)), 'process cycles')
            return sum((t.dwHighDateTime << 32) | t.dwLowDateTime for t in times[2:]) / 10000, cycles.value

        wait(lambda: '> ' in console_text(), 'initial monitor')
        initial_cpu, initial_cycles = counters()
        start = time.perf_counter()
        command('start')
        wait(lambda: window()[0] is not None, 'guest Window')
        original = window()[0]
        previous_crc = None
        next_frame = 0.0
        launch_time = None
        while time.perf_counter() - start < args.seconds:
            if kernel.WaitForSingleObject(process.handle, 0) == 0:
                raise RuntimeError('Product exited during observation')
            elapsed = time.perf_counter() - start
            if args.sample_rip and elapsed >= 3:
                if sampler is None:
                    from host_samples import HostSamples
                    sampler = HostSamples(kernel, process)
                sampler.sample(round(elapsed * 1000))
            if elapsed < next_frame:
                time.sleep(0.01)
                continue
            next_frame = elapsed + 0.3
            hwnd, title = window()
            if hwnd != original:
                raise RuntimeError('Guest Window unexpectedly replaced')
            frame = capture(user, gdi, hwnd)
            if frame:
                width, height, pixels = frame
                # Ignore the top title/menu area and bottom status/clock area.
                region = pixels[80 * width * 4:min(height, 440) * width * 4]
                crc = f'{zlib.crc32(region):08x}'
                if (width, height, crc) != previous_crc:
                    cpu, cycles = counters()
                    row = dict(wall_ms=round((time.perf_counter() - start) * 1000), cpu_ms=cpu - initial_cpu,
                               cycles=cycles - initial_cycles, width=width, height=height, crc=crc, title=title,
                               nonuniform=len(set(pixels[0::4])) > 1)
                    rows.append(row)
                    png(args.work / f'frame-{len(rows):04}.png', width, height, pixels)
                    print(json.dumps(row), flush=True)
                    previous_crc = width, height, crc
                if width == 640 and height == 480 and crc == args.complete_crc and launch_time is None:
                    if not args.launch_selected:
                        result['endpoint'] = 'requested_pixel_checkpoint'
                        break
                    cpu, cycles = counters()
                    launch_time = time.perf_counter()
                    result['launch'] = dict(wall_ms=round((launch_time - start) * 1000),
                        cpu_ms=cpu - initial_cpu, cycles=cycles - initial_cycles,
                        input='injected Window Enter make/break; not physical or RDP input')
                    require(user.PostMessageW(hwnd, 0x100, 13, 1 | (0x1c << 16)), 'Enter make')
                    require(user.PostMessageW(hwnd, 0x101, 13, 1 | (0x1c << 16) | (3 << 30)), 'Enter break')
                if launch_time is not None and time.perf_counter() - launch_time >= 30:
                    result['endpoint'] = 'post_launch_observation_limit'
                    break
            time.sleep(0.01 if args.sample_rip else 0.3)
        if sampler:
            result['host_samples'] = dict(thread_id=sampler.tid, image_base=sampler.base,
                samples=sampler.rows, failures=sampler.failures,
                suspended_seconds=sampler.suspended_seconds)
            sampler.close()
        command('pause')
        wait(lambda: '(Paused)' in window()[1], 'pause')
        command('resume')
        wait(lambda: window()[0] == original and '(Running)' in window()[1], 'resume original Window')
        command('exit')
        require(kernel.WaitForSingleObject(process.handle, 10000) == 0, 'product exit')
        code = W.DWORD()
        require(kernel.GetExitCodeProcess(process.handle, C.byref(code)), 'exit status')
        if code.value:
            raise RuntimeError(f'Product exit code {code.value}')
        result.update(pid=process.pid, samples=rows, pause_resume_exit=True,
                      initial_cpu_ms=initial_cpu, initial_cycles=initial_cycles)
        if not any(row['nonuniform'] for row in rows):
            raise RuntimeError('No nonuniform client image was captured')
        return result
    finally:
        if sampler:
            sampler.close()
        if process.handle and kernel.WaitForSingleObject(process.handle, 0) != 0:
            require(kernel.TerminateProcess(process.handle, 1), 'terminate owned child')
            require(kernel.WaitForSingleObject(process.handle, 10000) == 0, 'owned child termination')
        for handle in (input_handle, output_handle, process.thread, process.handle):
            if handle and handle != invalid:
                kernel.CloseHandle(handle)
        kernel.FreeConsole()
        if desk:
            require(user.CloseDesktop(desk), 'close private desktop')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('exe', 'ini', 'card', 'disk', 'cmos', 'work'):
        parser.add_argument('--' + name, required=True, type=Path)
    parser.add_argument('--seconds', type=int, default=180)
    parser.add_argument('--complete-crc', help='CRC32 of the documented 640x480 icon region')
    parser.add_argument('--sample-rip', action='store_true', help='sample the x64 CPU-active host thread; changes timing')
    parser.add_argument('--launch-selected', action='store_true',
        help='at the pixel checkpoint inject Enter, then observe for 30 seconds; does not assert launch completion')
    args = parser.parse_args()
    if not 1 <= args.seconds <= 300:
        parser.error('--seconds must be 1..300')
    if args.launch_selected and not args.complete_crc:
        parser.error('--launch-selected requires --complete-crc')
    args.work = args.work.resolve()
    sources = {n: getattr(args, n).resolve(strict=True) for n in ('exe', 'ini', 'card', 'disk', 'cmos')}
    if args.sample_rip:
        with sources['exe'].open('rb') as image:
            image.seek(0x3c)
            image.seek(struct.unpack('<I', image.read(4))[0] + 4)
            if image.read(2) != b'\x64\x86':
                parser.error('--sample-rip requires an AMD64 executable')
    if args.work.exists():
        parser.error('--work must not already exist')
    if sources['card'].stat().st_size != 16777216 or sources['cmos'].stat().st_size != 128:
        parser.error('System Card must be 16 MiB and CMOS seed 128 bytes')
    before = {n: sha(p) for n, p in sources.items()}
    app = args.work / 'product/assets/myob300'
    media = args.work / 'nxvm-assets/media-nxvm/ob300'
    app.mkdir(parents=True)
    media.mkdir(parents=True)
    executable = app / sources['exe'].name
    for source, destination in ((sources['exe'], executable), (sources['cmos'], app / 'myob300.cmos'),
            (sources['card'], media / 'system10-aba-common.bin'), (sources['disk'], media / 'ob300-c.img')):
        shutil.copyfile(source, destination)
    config = configparser.ConfigParser()
    config.read(sources['ini'])
    config['presentation'].update(display='window', console_control='1')
    config['media']['fixed_disk0'] = '../../../nxvm-assets/media-nxvm/ob300/ob300-c.img|overlay'
    with (app / 'myob300.ini').open('w', newline='\n') as output:
        config.write(output)
    result = {'input_sha256': before, 'probe_sha256': sha(Path(__file__)),
              'region': [0, 80, 640, 440], 'poll_seconds': 0.3}
    try:
        result.update(observe(args, executable))
    finally:
        result['inputs_unchanged'] = all(sha(p) == before[n] for n, p in sources.items())
        (args.work / 'result.json').write_text(json.dumps(result, indent=2) + '\n', newline='\n')
    if not result['inputs_unchanged']:
        raise RuntimeError('An original input changed during observation')
    expected = 'post_launch_observation_limit' if args.launch_selected else 'requested_pixel_checkpoint'
    if args.complete_crc and result['endpoint'] != expected:
        raise RuntimeError('Requested pixel checkpoint was not reached')


if __name__ == '__main__':
    main()
