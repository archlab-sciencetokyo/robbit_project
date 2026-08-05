import asyncio
import queue
import threading
import tkinter as tk
from tkinter import messagebox, ttk

try:
    from bleak import BleakClient, BleakScanner
except ImportError:
    BleakClient = None
    BleakScanner = None


DEVICE_NAME = "Bcar-ESP32"
NORDIC_RX_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
NORDIC_TX_UUID = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

PARAMETERS = [
    ("1", "target"),
    ("2", "Kp"),
    ("3", "Ki"),
    ("4", "Kd"),
    ("5", "pwm_base"),
    ("6", "V_MAX"),
]


class BleParameterClient:
    def __init__(self, ui_queue):
        self.ui_queue = ui_queue
        self.loop = asyncio.new_event_loop()
        self.thread = threading.Thread(target=self._run_loop, daemon=True)
        self.client = None
        self.connected = False
        self.thread.start()

    def _run_loop(self):
        asyncio.set_event_loop(self.loop)
        self.loop.run_forever()

    def run(self, coro):
        return asyncio.run_coroutine_threadsafe(coro, self.loop)

    def connect(self):
        self.run(self._connect())

    def disconnect(self):
        self.run(self._disconnect())

    def refresh(self):
        self.send_raw("r")

    def send_parameter(self, number, value):
        self.send_raw(f"{number} {value}")

    def send_raw(self, command):
        self.run(self._send(command))

    async def _connect(self):
        if BleakClient is None or BleakScanner is None:
            self.ui_queue.put(("error", "Python package 'bleak' is not installed"))
            self.ui_queue.put(("status", "Disconnected"))
            return

        if self.connected:
            self.ui_queue.put(("status", "Already connected"))
            return

        self.ui_queue.put(("status", "Scanning..."))
        devices = await BleakScanner.discover()
        address = ""
        for device in devices:
            if device.name == DEVICE_NAME:
                address = device.address
                break

        if not address:
            self.ui_queue.put(("error", "BLE connection error: Make sure robbit is switched on"))
            self.ui_queue.put(("status", "Disconnected"))
            return

        self.ui_queue.put(("status", f"Connecting to {address}..."))
        client = BleakClient(address)
        await client.connect()

        services = client.services
        found_rx = False
        found_tx = False
        for service in services:
            for characteristic in service.characteristics:
                uuid = characteristic.uuid.lower()
                found_rx = found_rx or uuid == NORDIC_RX_UUID
                found_tx = found_tx or uuid == NORDIC_TX_UUID

        if not found_rx or not found_tx:
            await client.disconnect()
            self.ui_queue.put(("error", "Nordic UART characteristics were not found"))
            self.ui_queue.put(("status", "Disconnected"))
            return

        await client.start_notify(NORDIC_TX_UUID, self._handle_rx)
        self.client = client
        self.connected = True
        self.ui_queue.put(("connected", True))
        self.ui_queue.put(("status", f"Connected: {address}"))
        await self._send("r")

    async def _disconnect(self):
        if self.client is not None and self.client.is_connected:
            await self.client.disconnect()
        self.client = None
        self.connected = False
        self.ui_queue.put(("connected", False))
        self.ui_queue.put(("status", "Disconnected"))

    async def _send(self, command):
        if self.client is None or not self.client.is_connected:
            self.ui_queue.put(("error", "Not connected"))
            return

        data = (command.strip() + "\n").encode("utf-8")
        await self.client.write_gatt_char(NORDIC_RX_UUID, data, response=False)
        self.ui_queue.put(("status", f"Sent: {command.strip()}"))

    def _handle_rx(self, _, data):
        text = data.decode("utf-8", errors="ignore")
        for line in text.splitlines():
            line = line.strip()
            if line:
                self.ui_queue.put(("parameters", line))


class RobbitBleApp:
    def __init__(self, root):
        self.root = root
        self.root.title("robbit-esp BLE Parameters")
        self.root.geometry("420x360")
        self.root.minsize(380, 320)

        self.ui_queue = queue.Queue()
        self.client = BleParameterClient(self.ui_queue)
        self.entries = {}
        self.value_labels = {}

        self._build_ui()
        self._set_connected(False)
        self.root.after(50, self._poll_ui_queue)
        self.root.protocol("WM_DELETE_WINDOW", self._close)

    def _build_ui(self):
        outer = ttk.Frame(self.root, padding=12)
        outer.pack(fill=tk.BOTH, expand=True)

        top = ttk.Frame(outer)
        top.pack(fill=tk.X)

        self.connect_button = ttk.Button(top, text="Connect", command=self.client.connect)
        self.connect_button.pack(side=tk.LEFT)

        self.disconnect_button = ttk.Button(top, text="Disconnect", command=self.client.disconnect)
        self.disconnect_button.pack(side=tk.LEFT, padx=(8, 0))

        self.refresh_button = ttk.Button(top, text="Refresh", command=self.client.refresh)
        self.refresh_button.pack(side=tk.LEFT, padx=(8, 0))

        self.status_var = tk.StringVar(value="Disconnected")
        ttk.Label(outer, textvariable=self.status_var).pack(fill=tk.X, pady=(8, 12))

        table = ttk.Frame(outer)
        table.pack(fill=tk.BOTH, expand=True)

        ttk.Label(table, text="Parameter").grid(row=0, column=0, sticky="w")
        ttk.Label(table, text="Current").grid(row=0, column=1, sticky="w", padx=(12, 0))
        ttk.Label(table, text="New Value").grid(row=0, column=2, sticky="w", padx=(12, 0))

        for row, (number, name) in enumerate(PARAMETERS, start=1):
            ttk.Label(table, text=name).grid(row=row, column=0, sticky="w", pady=4)

            current = tk.StringVar(value="-")
            self.value_labels[number] = current
            ttk.Label(table, textvariable=current, width=10).grid(
                row=row, column=1, sticky="w", padx=(12, 0), pady=4
            )

            entry = ttk.Entry(table, width=12)
            self.entries[number] = entry
            entry.grid(row=row, column=2, sticky="ew", padx=(12, 0), pady=4)

            ttk.Button(
                table,
                text="Send",
                command=lambda n=number: self._send_one(n),
            ).grid(row=row, column=3, sticky="ew", padx=(8, 0), pady=4)

        table.columnconfigure(2, weight=1)

        bottom = ttk.Frame(outer)
        bottom.pack(fill=tk.X, pady=(12, 0))

        self.send_all_button = ttk.Button(bottom, text="Send All", command=self._send_all)
        self.send_all_button.pack(side=tk.RIGHT)

    def _send_one(self, number):
        value = self.entries[number].get().strip()
        if not value:
            messagebox.showwarning("Missing value", "Enter a value before sending.")
            return
        self.client.send_parameter(number, value)

    def _send_all(self):
        sent = False
        for number, _ in PARAMETERS:
            value = self.entries[number].get().strip()
            if value:
                self.client.send_parameter(number, value)
                sent = True
        if not sent:
            messagebox.showwarning("Missing value", "Enter at least one value before sending.")

    def _poll_ui_queue(self):
        while True:
            try:
                kind, payload = self.ui_queue.get_nowait()
            except queue.Empty:
                break

            if kind == "status":
                self.status_var.set(payload)
            elif kind == "error":
                messagebox.showerror("BLE Error", payload)
            elif kind == "connected":
                self._set_connected(payload)
            elif kind == "parameters":
                self._update_parameters(payload)

        self.root.after(50, self._poll_ui_queue)

    def _update_parameters(self, line):
        values = [value.strip() for value in line.split(",")]
        for index, value in enumerate(values[:len(PARAMETERS)]):
            number, _ = PARAMETERS[index]
            self.value_labels[number].set(value)

    def _set_connected(self, connected):
        state = tk.NORMAL if connected else tk.DISABLED
        self.disconnect_button.configure(state=state)
        self.refresh_button.configure(state=state)
        self.send_all_button.configure(state=state)
        self.connect_button.configure(state=tk.DISABLED if connected else tk.NORMAL)
        for entry in self.entries.values():
            entry.configure(state=state)

    def _close(self):
        self.client.disconnect()
        self.root.after(100, self.root.destroy)


def main():
    root = tk.Tk()
    RobbitBleApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
