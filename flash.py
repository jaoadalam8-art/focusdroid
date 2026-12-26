"""FocusDroid USB installer for the classic 4 MB ESP32 CYD."""
from pathlib import Path
import subprocess, sys, hashlib, re
ROOT = Path(__file__).resolve().parent
parts = [('0x1000','bootloader.bin'),('0x8000','partitions.bin'),('0xe000','boot_app0.bin'),('0x10000','FocusDroid.bin')]
def arguments(port):
    args=[sys.executable,'-m','esptool','--chip','esp32','--port',port,'--baud','460800','write_flash','--flash_mode','dio','--flash_freq','40m','--flash_size','4MB']
    checks=(ROOT/'SHA256SUMS.txt').read_text().splitlines()
    for offset,name in parts:
        path=ROOT/'firmware'/name
        if hashlib.sha256(path.read_bytes()).hexdigest()+'  firmware/'+name not in checks:
            raise SystemExit('Integrity check failed for '+name)
        args.extend([offset,str(path)])
    return args
if __name__=='__main__':
    from serial.tools import list_ports
    ports=list(list_ports.comports())
    for p in ports: print(p.device, p.description)
    if not ports: sys.exit('No port found. Connect the board with a USB data cable and check its driver.')
    port=input('Type the CYD port shown above (e.g. COM6) or press Enter to cancel: ').strip()
    if port.lower() not in [p.device.lower() for p in ports]: sys.exit('Cancelled. No write.')
    args=arguments(port)
    print('This replaces the firmware and partition table on',port)
    if input('Confirm 4MB ESP32 CYD, ST7789, Huge APP. Type FLASH to continue: ')!='FLASH': sys.exit('Cancelled.')
    subprocess.run(args,check=True)
    print('Write complete. Press EN/RESET if the display does not restart.')
