#!/usr/bin/env python3
import os, sys, termios, select, glob

ports = sorted(glob.glob('/dev/ttyUSB*') + glob.glob('/dev/ttyACM*'))
if not ports:
    print("No /dev/ttyUSB* or /dev/ttyACM* found. Plug in ESP32.")
    sys.exit(1)

port = sys.argv[1] if len(sys.argv) > 1 else ports[0]
print(f"Monitoring {port} at 115200 baud (Ctrl+C to exit)...")

fd = os.open(port, os.O_RDONLY | os.O_NOCTTY | os.O_NONBLOCK)
attrs = termios.tcgetattr(fd)
attrs[0] = 0
attrs[1] = 0
attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
attrs[3] = 0
attrs[4] = termios.B115200
attrs[5] = termios.B115200
termios.tcsetattr(fd, termios.TCSANOW, attrs)

try:
    while True:
        r, _, _ = select.select([fd], [], [], 0.2)
        if r:
            try:
                data = os.read(fd, 1024)
            except BlockingIOError:
                continue
            if data:
                sys.stdout.write(data.decode('utf-8', errors='replace'))
                sys.stdout.flush()
except KeyboardInterrupt:
    print("\nClosed.")
finally:
    os.close(fd)
