#!/usr/bin/env python3
"""
Lumen Desk — PC monitor.
Sends CPU/RAM/GPU load, temperatures and network throughput to the Lumen Desk screen every 2 s.

Install: pip install psutil requests      (optional: pip install nvidia-ml-py for NVIDIA GPUs)
Run:     python pc_monitor.py lumendesk.local     (or the device IP address)
"""
import sys
import time
import socket
import platform

try:
    import psutil
    import requests
except ImportError:
    sys.exit("Missing libraries. Run: pip install psutil requests")

HOST = sys.argv[1] if len(sys.argv) > 1 else "lumendesk.local"
INTERVAL = float(sys.argv[2]) if len(sys.argv) > 2 else 2.0
URL = f"http://{HOST}/api/pc"

# --- GPU (NVIDIA via NVML, if available) ---
gpu_handle = None
try:
    import pynvml

    pynvml.nvmlInit()
    gpu_handle = pynvml.nvmlDeviceGetHandleByIndex(0)
except Exception:
    pynvml = None


def gpu_stats():
    if gpu_handle is None:
        return None, None
    try:
        util = pynvml.nvmlDeviceGetUtilizationRates(gpu_handle).gpu
        temp = pynvml.nvmlDeviceGetTemperature(gpu_handle, pynvml.NVML_TEMPERATURE_GPU)
        return float(util), float(temp)
    except Exception:
        return None, None


def cpu_temp():
    try:
        temps = psutil.sensors_temperatures()  # Linux / some BSDs
    except (AttributeError, Exception):
        return None
    for key in ("coretemp", "k10temp", "zenpower", "cpu_thermal", "acpitz"):
        if key in temps and temps[key]:
            return float(max(t.current for t in temps[key]))
    return None


def main():
    name = socket.gethostname()[:23]
    print(f"Lumen Desk monitor -> {URL}  (Ctrl+C to stop)")
    last_net = psutil.net_io_counters()
    last_t = time.time()
    psutil.cpu_percent(None)
    disk_path = "C:\\" if platform.system() == "Windows" else "/"
    while True:
        time.sleep(INTERVAL)
        now = time.time()
        net = psutil.net_io_counters()
        dt = max(0.1, now - last_t)
        down = (net.bytes_recv - last_net.bytes_recv) / 1024 / dt
        up = (net.bytes_sent - last_net.bytes_sent) / 1024 / dt
        last_net, last_t = net, now
        mem = psutil.virtual_memory()
        data = {
            "name": name,
            "cpu": psutil.cpu_percent(None),
            "ram": mem.percent,
            "ramUsed": round((mem.total - mem.available) / 1024**3, 1),
            "ramTotal": round(mem.total / 1024**3, 1),
            "disk": psutil.disk_usage(disk_path).percent,
            "down": round(down, 1),
            "up": round(up, 1),
        }
        g, gt = gpu_stats()
        if g is not None:
            data["gpu"] = g
            data["gpuT"] = gt
        ct = cpu_temp()
        if ct is not None:
            data["cpuT"] = ct
        try:
            requests.post(URL, json=data, timeout=2)
        except requests.RequestException as e:
            print("Cannot reach Lumen Desk:", e)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
