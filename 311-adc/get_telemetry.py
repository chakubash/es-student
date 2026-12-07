import argparse
import csv
import time

import matplotlib
import serial
from serial.tools import list_ports

matplotlib.use("Agg")
import matplotlib.pyplot as plt

VENDOR_ID = 0x2E8A
PRODUCT_ID = 0x000A


def find_board():
    return next((p for p in list_ports.comports()
                 if (p.vid, p.pid) == (VENDOR_ID, PRODUCT_ID)), None)


def parse_record(line):
    parts = line.split()
    if len(parts) != 4 or parts[0] != "tm:":
        return None
    try:
        return int(parts[1]), float(parts[2]), float(parts[3])
    except ValueError:
        return None


def collect(device, seconds, period_ms, actions=()):
    records = []
    schedule = iter(actions)
    next_action = next(schedule, None)
    pending = b""
    with serial.Serial(device, timeout=0.04, write_timeout=1) as port:
        time.sleep(0.2)
        port.reset_input_buffer()
        port.write(f"tm_start {period_ms}\r".encode("ascii"))
        started = time.monotonic()
        try:
            while (elapsed := time.monotonic() - started) < seconds:
                if next_action is not None and elapsed >= next_action[0]:
                    port.write((next_action[1] + "\r").encode("ascii"))
                    next_action = next(schedule, None)
                pending += port.read(port.in_waiting or 1)
                *lines, pending = pending.split(b"\n")
                for line in lines:
                    record = parse_record(line.decode("ascii", "replace"))
                    if record is not None:
                        records.append(record)
        finally:
            if actions:
                port.write(b"charge_off\r")
            port.write(b"tm_stop\r")
    return records


def save_csv(records, name):
    start_us = records[0][0]
    with open(name, "w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(["time_s", "voltage_v", "temp_c"])
        for time_us, voltage, temp in records:
            writer.writerow([f"{(time_us - start_us) / 1e6:.6f}", f"{voltage:.3f}", f"{temp:.1f}"])


def load_csv(name):
    with open(name, newline="", encoding="utf-8") as file:
        rows = [(float(row["time_s"]), float(row["voltage_v"]), float(row["temp_c"]))
                for row in csv.DictReader(file)]
    if not rows:
        raise ValueError("В CSV нет записей")
    return tuple(zip(*rows))


def plot(csv_name, png_name):
    times, volts, temps = load_csv(csv_name)
    fig, (top, bottom) = plt.subplots(2, 1, sharex=True, figsize=(8, 5))
    top.plot(times, volts)
    top.set_ylabel("Напряжение на GP26, В")
    bottom.plot(times, temps, color="tab:orange")
    bottom.set_ylabel("Температура, °C")
    bottom.set_xlabel("Время с начала записи, с")
    for ax in (top, bottom):
        ax.grid()
    fig.tight_layout()
    fig.savefig(png_name)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Сбор телеметрии 311-adc")
    parser.add_argument("--seconds", type=float, default=10)
    parser.add_argument("--period", type=int, default=100)
    parser.add_argument("--plot", metavar="CSV")
    args = parser.parse_args()
    if args.plot:
        plot(args.plot, "telemetry.png")
        return
    if args.seconds <= 0 or not 10 <= args.period <= 0xFFFFFFFF:
        parser.error("Нужна положительная длительность и период от 10 до 4294967295 мс")
    board = find_board()
    if board is None:
        raise SystemExit("Плата не найдена. Проверьте кабель и прошивку прибора.")
    records = collect(board.device, args.seconds, args.period)
    if not records:
        raise SystemExit("Прибор не прислал телеметрию")
    save_csv(records, "telemetry.csv")
    plot("telemetry.csv", "telemetry.png")
    print(f"Записей {len(records)}, сохранены в telemetry.csv и telemetry.png")


if __name__ == "__main__":
    main()
