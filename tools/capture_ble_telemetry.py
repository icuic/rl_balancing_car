#!/usr/bin/env python3
"""Capture Yahboom FFE1 BLE notifications and decode telemetry as CSV."""

import argparse
import csv
import sys
import time

import dbus
import dbus.mainloop.glib
from gi.repository import GLib

from decode_telemetry import FIELDS, FrameDecoder

BLUEZ = "org.bluez"
OBJECT_MANAGER = "org.freedesktop.DBus.ObjectManager"
PROPERTIES = "org.freedesktop.DBus.Properties"
ADAPTER = "org.bluez.Adapter1"
DEVICE = "org.bluez.Device1"
CHARACTERISTIC = "org.bluez.GattCharacteristic1"
FFE1 = "0000ffe1-0000-1000-8000-00805f9b34fb"


def managed_objects(bus):
    root = bus.get_object(BLUEZ, "/")
    return dbus.Interface(root, OBJECT_MANAGER).GetManagedObjects()


def find_device(bus, address, scan_seconds):
    wanted = address.upper()
    deadline = time.monotonic() + scan_seconds
    adapter_path = None
    discovery_adapter = None

    while True:
        objects = managed_objects(bus)
        for path, interfaces in objects.items():
            if ADAPTER in interfaces and adapter_path is None:
                adapter_path = path
            if DEVICE in interfaces and str(interfaces[DEVICE].get("Address", "")).upper() == wanted:
                if discovery_adapter is not None:
                    discovery_adapter.StopDiscovery()
                return path
        if adapter_path is None or time.monotonic() >= deadline:
            raise SystemExit("BLE device not found: " + address)
        adapter = dbus.Interface(bus.get_object(BLUEZ, adapter_path), ADAPTER)
        discovery_adapter = adapter
        try:
            adapter.StartDiscovery()
        except dbus.exceptions.DBusException as error:
            if error.get_dbus_name() != "org.bluez.Error.InProgress":
                raise
        time.sleep(0.5)


def wait_for_services(bus, device_path, timeout):
    device_object = bus.get_object(BLUEZ, device_path)
    device = dbus.Interface(device_object, DEVICE)
    properties = dbus.Interface(device_object, PROPERTIES)
    connected_here = not properties.Get(DEVICE, "Connected")
    if connected_here:
        device.Connect()

    deadline = time.monotonic() + timeout
    while not properties.Get(DEVICE, "ServicesResolved"):
        if time.monotonic() >= deadline:
            raise SystemExit("timed out resolving BLE services")
        time.sleep(0.1)
    return device, connected_here


def find_characteristic(bus, device_path):
    for path, interfaces in managed_objects(bus).items():
        characteristic = interfaces.get(CHARACTERISTIC)
        if path.startswith(device_path + "/") and characteristic:
            if str(characteristic.get("UUID", "")).lower() == FFE1:
                return path
    raise SystemExit("FFE1 telemetry characteristic not found")


def row(values):
    base = values[:14]
    return base + (base[1] / 72.0, base[2] / 72.0)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("address", help="YahBoom_BL Bluetooth address")
    parser.add_argument("--scan-seconds", type=float, default=10.0)
    args = parser.parse_args()

    dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
    bus = dbus.SystemBus()
    device_path = find_device(bus, args.address, args.scan_seconds)
    device, connected_here = wait_for_services(bus, device_path, args.scan_seconds)
    characteristic_path = find_characteristic(bus, device_path)
    characteristic = dbus.Interface(bus.get_object(BLUEZ, characteristic_path), CHARACTERISTIC)
    decoder = FrameDecoder()
    writer = csv.writer(sys.stdout)
    writer.writerow(FIELDS)
    sys.stdout.flush()

    def properties_changed(interface, changed, _invalidated, path=None):
        if interface != CHARACTERISTIC or path != characteristic_path or "Value" not in changed:
            return
        for values in decoder.feed(bytes(changed["Value"])):
            writer.writerow(row(values))
            sys.stdout.flush()

    bus.add_signal_receiver(
        properties_changed,
        dbus_interface=PROPERTIES,
        signal_name="PropertiesChanged",
        path_keyword="path",
    )
    characteristic.StartNotify()
    try:
        GLib.MainLoop().run()
    except KeyboardInterrupt:
        pass
    finally:
        try:
            characteristic.StopNotify()
        except dbus.exceptions.DBusException:
            pass
        if connected_here:
            try:
                device.Disconnect()
            except dbus.exceptions.DBusException:
                pass
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
